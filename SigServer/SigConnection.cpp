#include"SigConnection.h"

SigConnection::SigConnection(TaskScheduler* scheduler, int socket)
:TcpConnection(scheduler,socket),state_(NONE)
{
    //设置回调函数处理读数据
    this->SetReadCallback([this](std::shared_ptr<TcpConnection> conn,BufferReader& buffer){
        return this->OnRead(buffer);
    });
    //设置关闭回调，释放资源
    this->SetCloseCallback([this](std::shared_ptr<TcpConnection> conn){
        this->Disconnect();
    });
}
SigConnection:: ~SigConnection()
{
    Clear();
}
void SigConnection::DisConnected()//断开连接
{
    Clear();
}
void SigConnection::AddCustom(const std::string& code)//添加客户端,可能是拉流器，也可能是推流器
{
    for(const auto idefy:objectCodes_){
        if(idefy==code)//目标客户端已经添加
        {
            return ;
        }
    }
    objectCodes_.push_back(code);
}
void SigConnection::RmoveCustom(const std::string& code)//移除客户端
{
    if(objectCodes_.empty())
    {
        return;
    }
    objectCodes_.erase(std::remove(objectCodes_.begin(),objectCodes_.end(),code),objectCodes_.end());
    if(objectCodes_.empty())
    {
        state_=IDLE;//说明当前没有控制端，自己也不是控制端
    }
}
bool SigConnection::OnRead(BufferReader& buffer)//处理读消息
{
    while(buffer.ReadableBytes()>0)
    {
        HandleMessage(buffer);
    }
    return true;
}
void SigConnection::HandleMessage(BufferReader& buffer)//处理消息
{
    if(buffer.ReadableBytes()<sizeof(packet_head))
    {
        //数据不完整
        return;
    }
    packet_head* data=(packet_head*)buffer.Peek();
    if(buffer.ReadableBytes()<data->len)//数据还是不完整
    {
        return;
    }
    switch (data->cmd)

    {
    case JOIN:
        HandleJoin(data);
        break;
    case OBTAINSTREAM:
        HandleObtainStream(data);
        break;
    case CREATESTREAM:
        HandleCreateStream(data);
        break;
    case DELETESTREAM:
        HandleDeleteStream(data);
        break;
    case MOUSE:
 
    case MOUSEMOVE:

    case KEY:

    case WHEEL:
        HandleOtherMessage(data);
        break;        
    default:
        break;
    }
    //更新缓冲区
    buffer.Retrieve(data->len);
}
void SigConnection::Clear()
{
    state_=CLOSE;
    conn_=nullptr;
    DeleteStream_body body;//通知所有关心者删除流的通知
    for(auto iter:objectCodes_)
    {
        TcpConnection::Ptr con=ConnectManage::getInstance()->QueryConn(iter);
        if(con)
        {
            auto ctrcon=std::dynamic_pointer_cast<SigConnection>(con);
            if(ctrcon)
            {
                ctrcon->RmoveCustom(code_);
            }
            body.SetStreamCount(ctrcon->objectCodes_.size());
            con->Send((const char*)&body,body.len);
        }
    }
    objectCodes_.clear();
    ConnectManage::getInstance()->RmvConn(code_);
    printf("con size:%lu\n",ConnectManage::getInstance()->Size());
}

void SigConnection::HandleJoin(const packet_head *data)
{
    //准备一个应答
    JoinReply_body reply_body;
    Join_body* body=(Join_body*)data;
    if(this->IsNoJion())
    {
        std::string code=body->GetId();
        TcpConnection::Ptr ptr=ConnectManage::getInstance()->QueryConn(code);//是否已经存在
        if(ptr)
        {
            reply_body.SetCode(ERROR);
            this->Send((const char*)&reply_body,reply_body.len);
            return;
        }
        code_=code;
        state_=IDLE;
        ConnectManage::getInstance()->AddConn(code,shared_from_this());
        printf("jion count:%lu\n",ConnectManage::getInstance()->Size());
        reply_body.SetCode(SUCESSFUL);
        this->Send((const char*)&reply_body,reply_body.len);
        return;
    }
    //如果已经注册了
    reply_body.SetCode(ERROR);
    this->Send((const char*)&reply_body,reply_body.len);
    return;
}

void SigConnection::HandleObtainStream(const packet_head *data)
{
    ObtainStream_body* body=(ObtainStream_body*)data;
    return this->DoObtainStream(body);
}

void SigConnection::HandleCreateStream(const packet_head *data)
{
    CtreatStream_body* body=(CtreatStream_body*)data;
    return this->DoCreateStream(body);
}

void SigConnection::HandleDeleteStream(const packet_head *data)
{
    if(this->IsBusy())
    {
        Clear();
    }
}

void SigConnection::HandleOtherMessage(const packet_head *data)
{
    //鼠标，键盘消息，转发
    if(conn_ && state_==PULLER)//说明当前是在拉流
    {
        conn_->Send((const char*)data,data->len);
    }
}

void SigConnection::DoObtainStream(const packet_head *data)
{
    ObtainStreamReplay_body reply;
    CtreatStream_body create_reply;
    memset(&reply, 0, sizeof(ObtainStreamReplay_body));
    reply.cmd = OBTAINSTREAM;
    reply.len = sizeof(ObtainStreamReplay_body);
    reply.result=ERROR;
    memset(&create_reply, 0, sizeof(CtreatStream_body));
    create_reply.cmd = CREATESTREAM;
    create_reply.len = sizeof(CtreatStream_body);

    std::string code=((ObtainStream_body*)data)->GetUuid();
    TcpConnection::Ptr conn=ConnectManage::getInstance()->QueryConn(code);
    if(!conn)
    {
        printf("%s\n",code.c_str());
        printf("远程目标不存在\n");
        reply.SetCode(ERROR);
        this->Send((const char*)&reply,reply.len);
        return;
    }
    if(conn==shared_from_this())//不能控制自己
    {
        printf("不能控制自己\n");
        reply.SetCode(ERROR);
        this->Send((const char*)&reply,reply.len);
        return;
    }
    if(this->IsIdle())//本身是空闲，就去获取流
    {
        auto con =std::dynamic_pointer_cast<SigConnection>(conn);
        switch (con->GetRoleState())
        {
        case IDLE://目标是空闲，通知他去推流
            printf("目标空闲\n");
            this->state_=PULLER;
            this->AddCustom(code);//添加被控端
            con->AddCustom(code_);//被控端需要添加控制端
            reply.SetCode(SUCESSFUL);
            //this->Send((const char*)&reply,reply.len);
            conn_=conn;//我们就可以通过这个目标(被控端)连接器来转发消息
            //通知被控端创建流
            conn->Send((const char*)&create_reply,create_reply.len);

            break;
        case NONE:
            printf("目标没上线\n");
            reply.SetCode(ERROR);
            this->Send((const char*)&reply,reply.len);
            break;
        case CLOSE:
            printf("目标离线\n");
            reply.SetCode(ERROR);
            this->Send((const char*)&reply,reply.len);
            break;
        case PULLER://目标拉流(控制端) 控制端不能控制控制端
            printf("目标忙碌\n");
            reply.SetCode(ERROR);
            this->Send((const char*)&reply,reply.len);
            break; 
        case PUSHER://推流说明他是被控端，我们可以去拉流
            if(con->GetStreamAddr().empty())//异常
            {
                printf("目标正在推流，但是流地址异常\n");
                reply.SetCode(ERROR);
                this->Send((const char*)&reply,reply.len);
            }
            else//在推流，流地址正常
            {
                printf("目标正在推流\n");
                this->state_=PULLER;
                this->AddCustom(code);
                con->AddCustom(code_);
                //在推流 流已经存在 不需要重新创建流 只需要播放流
                PlayStream_body play_body;
                play_body.SetCode(SUCESSFUL);
                play_body.SetStreamAddr(con->GetStreamAddr());
                this->Send((const char*)&play_body,play_body.len);
            }
            break;  
        default:
            break;
        }
    }
    else//本身是忙碌
    {
        //返回错误
        reply.SetCode(ERROR);
        this->Send((const char*)&reply,reply.len);
    }
}

void SigConnection::DoCreateStream(const packet_head *data)
{
    PlayStream_body body;
    memset(&body, 0, sizeof(PlayStream_body));
    body.cmd = PLAYSTREAM;
    body.len = sizeof(PlayStream_body);
    body.result = ERROR;
    body.streamAddr.fill('\0');
    CtreatStreamReplay_body* reply=(CtreatStreamReplay_body*)data;
    streamAddr_=reply->GetStreamAddr();
    //判断所有连接的状态,如果连接器状态是空闲的话，我们就去回应
    for(auto ideft:objectCodes_)
    {
        TcpConnection::Ptr conn=ConnectManage::getInstance()->QueryConn(ideft);
        if(!conn)
        {
            this->RmoveCustom(ideft);
        }
        auto con=std::dynamic_pointer_cast<SigConnection>(conn);
        if(streamAddr_.empty())//流地址异常
        {
            con->state_=IDLE;
            body.SetCode(ERROR);
            con->Send((const char*)&body,body.len);
            continue;
        }
        switch (con->GetRoleState())
        {
        case NONE:
        case IDLE:
        case CLOSE:
        case PUSHER:
            body.SetCode(ERROR);
            this->RmoveCustom(con->GetCode());
            con->Send((const char*)&body,body.len);
            break;
        case PULLER:
            this->state_=PUSHER;
            body.SetCode(SUCESSFUL);
            body.SetStreamAddr(streamAddr_);
            printf("StreamAddr:%s\n",streamAddr_.c_str());
            con->Send((const char*)&body,body.len);
        default:
            break;
        }

    }
}
