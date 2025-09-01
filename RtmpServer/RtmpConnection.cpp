#include "RtmpConnection.h"

RtmpConnection::RtmpConnection(TaskScheduler *scheduler, int sockfd,Rtmp* rtmp):TcpConnection(scheduler,sockfd),rtmp_chunk_(new RtmpChunk())
,connection_state_(HANDSHAKE)
{
    peer_bandwidth_=rtmp->GetPeerBandwidth();
    acknowledgement_size_=rtmp->GetAcknowledgementSize();
    max_chunk_size_=rtmp->GetChunkSize();
    stream_path_=rtmp->GetStreamPath();
    stream_name_=rtmp->GetStreamName();
    app_=rtmp->GetApp();
    //设置回调函数处理读数据
    this->SetReadCallback([this](std::shared_ptr<TcpConnection> conn,BufferReader& buffer){
        return this->OnRead(buffer);
    });
    //设置关闭回调，释放资源
    this->SetCloseCallback([this](std::shared_ptr<TcpConnection> conn){
        this->OnClose();
    });
}

RtmpConnection::RtmpConnection(std::shared_ptr<RtmpServer> rtmp_server, TaskScheduler *scheduler, int sockfd)
:RtmpConnection(scheduler,sockfd,rtmp_server.get())
{
    handshake_.reset(new RtmpHandshake(RtmpHandshake::HANDSHAKE_C0C1));
    rtmp_server_=rtmp_server;
}

RtmpConnection::~RtmpConnection()
{
}

bool RtmpConnection::OnRead(BufferReader &buffer)//需要解析数据以及握手
{
    //printf("来消息了\n");
    bool ret=true;
    if(handshake_->IsCompleted())//是否握手完成
    {
        //printf("握手完成开始处理消息\n");
        //处理消息
        ret=HandleChunk(buffer);
    }
    else//握手
    {
        //printf("开始握手\n");
        std::shared_ptr<char> res(new char[4096],std::default_delete<char[]>());
        int res_size=handshake_->Parse(buffer,res.get(),4096);
        if(res_size<0){
            ret=false;
        }
        if(res_size>0){
            this->Send(res.get(),res_size);
        }
        if(handshake_->IsCompleted())
        {
            if(buffer.ReadableBytes()>0)
            {
                ret=HandleChunk(buffer);
            }
        }
    }
    return ret;
}

void RtmpConnection::OnClose()
{
    this->HandleDeleteStream();
}

bool RtmpConnection::HandleChunk(BufferReader &buffer)
{
    //printf("HandleChunk start\n");
    //处理块
    int ret=-1;
    do
    {
        RtmpMessage rtmp_msg;
        ret=rtmp_chunk_->Parse(buffer,rtmp_msg);
        if(ret>=0)//解析成功，需要处理message
        {
            if(ret==0)
            {
                //printf("缓冲区没有数据:%d\n",buffer.ReadableBytes());
                break;
            }
            if(rtmp_msg.IsCompleted())//完整的message
            {
                
                //printf("拿到完整消息开始处理\n");
                if(!HandleMessage(rtmp_msg))
                {
                    //printf("处理消息失败\n");
                    return false;
                }
                
            }

        }
        else{
            //printf("rtmp_chunk_->Parse failed\n");
            return false;
        }
        //printf("缓冲区数据:%d\n",buffer.ReadableBytes());
    } while (buffer.ReadableBytes()>0);
    //printf("HandleChunk success\n");
    return true;
}

bool RtmpConnection::HandleMessage(RtmpMessage &rtmp_msg)
{
    bool ret=true;
    //printf("type_id:%d\n",rtmp_msg.type_id);
    switch (rtmp_msg.type_id)
    {
    case RTMP_VIDEO://视频数据
        //printf("开始处理视频数据\n");
        ret=HandleVideo(rtmp_msg);
        break;
    case RTMP_AUDIO://音频数据
        //printf("开始处理音频数据\n");
        ret=HandleAudio(rtmp_msg);
        break;
    case RTMP_INVOKE://调用数据
        //printf("开始处理调用数据\n");
        ret=HandleInvoke(rtmp_msg);
        break;
    case RTMP_NOTIFY://通知数据
        //printf("开始处理通知数据\n");
        ret=HandleNotify(rtmp_msg);
        break;
    case RTMP_SET_CHUNK_SIZE:
        //printf("RTMP_SET_CHUNK_SIZE\n");
        rtmp_chunk_->SetInChunkSize(ReadUint32BE(rtmp_msg.playload.get()));
        
        break;
    default:
        break;
    }
    return ret;
}

bool RtmpConnection::HandleInvoke(RtmpMessage &rtmp_msg)
{
    //printf("开始处理调用信息\n");
    //处理消息
    bool ret=true;
    amf_decoder_.reset();//解析消息
    //解析消息名称
    int bytes_used=amf_decoder_.decode(rtmp_msg.playload.get(),rtmp_msg.length,1);
    
    if(bytes_used<0){
        return false;
    }
    std::string method=amf_decoder_.getString();
    printf("method:%s\n",method.c_str());
    //需要判断流是否创建
    if(rtmp_msg.stream_id==0){
        bytes_used+=amf_decoder_.decode(rtmp_msg.playload.get()+bytes_used,rtmp_msg.length-bytes_used);
        //处理连接或者创建流
        if(method=="connect")
        {
            //printf("开始处理连接\n");
            ret=HandleConnect();
        }
        else if(method=="createStream")
        {
            //printf("开始创建流\n");
            ret=HandleCreateStream();
        }

    }
    else if(rtmp_msg.stream_id==stream_id_)// 媒体流相关调用（如 publish/play）
    {
        //printf("流已经被创建\n");
        bytes_used+=amf_decoder_.decode(rtmp_msg.playload.get()+bytes_used,rtmp_msg.length-bytes_used,3);
        stream_name_=amf_decoder_.getString();
        stream_path_="/"+app_+"/"+stream_name_;

        if(rtmp_msg.length>bytes_used)
        {
            bytes_used+=amf_decoder_.decode(rtmp_msg.playload.get()+bytes_used,rtmp_msg.length-bytes_used);
        }
        if(method=="publish")
        {
            ret=HandlePublish();

        }
        else if(method=="play")
        {
            ret=HandlePlay();

        }
        else if(method=="DeleteStream")
        {
            ret=HandleDeleteStream();
        }

    }
    return ret;
}

bool RtmpConnection::HandleNotify(RtmpMessage &rtmp_msg)
{
    
    //准备解码器
    amf_decoder_.reset();
    //解析消息名称
    int bytes_used=amf_decoder_.decode(rtmp_msg.playload.get(),rtmp_msg.length,1);
    std::string method=amf_decoder_.getString();
    printf("HandleNotify method:%s\n",method.c_str());
    if(method=="@setDataFrame")
    {
        
        amf_decoder_.reset();
        bytes_used+=amf_decoder_.decode(rtmp_msg.playload.get()+bytes_used,rtmp_msg.length-bytes_used,1);
        if(bytes_used<0)
        {
            return false;
        }
        //是不是元数据
        if(amf_decoder_.getString()=="onMetaData")
        {
            printf("amf_decoder_.getString()==onMetaData\n");
            amf_decoder_.decode(rtmp_msg.playload.get()+bytes_used,rtmp_msg.length-bytes_used);
            meta_data_=amf_decoder_.getObjects();

        }
        //设置元数据
        //todo 获取session来设置元数据
        auto server=rtmp_server_.lock();
        if(!server)
        {
            printf("!server\n");
            return false;
        }
        auto session=rtmp_session_.lock();
        if(session)
        {
            printf("session\n");
            session->SendMetaData(meta_data_);
        }
    }
   
    return true;
}

bool RtmpConnection::HandleAudio(RtmpMessage &rtmp_msg)
{
    uint8_t type=RTMP_AUDIO;
    uint8_t* playload=(uint8_t*)rtmp_msg.playload.get();
    uint32_t length=rtmp_msg.length;
    uint8_t sound_format=(playload[0]>>4)&0x0f;//音频格式
    uint8_t code_id=playload[0]&0x0f;//编码id

    auto server=rtmp_server_.lock();
    if(!server)
    {
        return false;

    }
    auto session=rtmp_session_.lock();
    if(!session)
    {
        return false;
    }


    if((sound_format==RTMP_CODEC_ID_AAC)&&(playload[1]==0))//说明编码器为aac，第二字节为0说明音频数据为aac序列头
    {
        aac_sequence_header_size_=rtmp_msg.length;
        aac_sequence_header_.reset(new char[rtmp_msg.length],std::default_delete<char>());
        memcpy(aac_sequence_header_.get(),rtmp_msg.playload.get(),aac_sequence_header_size_);
        //todo 需要session来设置aac序列头
        session->SetAacSequenceHeader(aac_sequence_header_,aac_sequence_header_size_);

        type=RTMP_AAC_SEQUENCE_HANDER;
    }
    //todo 需要session发送音频数据

    session->SendMediaData(type,rtmp_msg.timestamp,rtmp_msg.playload,rtmp_msg.length);


    return true;
}

bool RtmpConnection::HandleVideo(RtmpMessage &rtmp_msg)
{
    uint8_t type=RTMP_VIDEO;
    uint8_t* playload=(uint8_t*)rtmp_msg.playload.get();
    uint32_t length=rtmp_msg.length;

    uint8_t frame_type=(playload[0]>>4)&0x0f;//视频格式,获取帧类型
    uint8_t code_id=playload[0]&0x0f;//视频编码id

    auto server=rtmp_server_.lock();
    if(!server)
    {
        return false;

    }
    auto session=rtmp_session_.lock();
    if(!session)
    {
        return false;
    }

    
    if(frame_type==1 && code_id == RTMP_CODEC_ID_H264 && playload[1]==0)//我们要更新264的序列头
    {
        avc_sequence_header_size_=rtmp_msg.length;
        avc_sequence_header_.reset(new char[rtmp_msg.length],std::default_delete<char>());
        memcpy(avc_sequence_header_.get(),rtmp_msg.playload.get(),avc_sequence_header_size_);
        //todo 需要session来设置avc序列头


        session->SetAvcSequenceHeader(avc_sequence_header_,avc_sequence_header_size_);

        type=RTMP_AVC_SEQUENCE_HANDER;
    }
    //todo 需要session发送视频数据
    session->SendMediaData(type,rtmp_msg.timestamp,rtmp_msg.playload,rtmp_msg.length);
    //printf("Handleaudio sucecess\n");
    return true;
}
bool RtmpConnection::HandleConnect()
{
    //printf("HandleConnect\n");
    if(!amf_decoder_.hasObject("app"))//是否存在app应用程序
    {
        //printf("amf_decoder_.hasObject\n");
        return false;
    }
    AmfObject amfobj=amf_decoder_.getObject("app");
    app_=amfobj.amf_string;//获取应用程序的值
    if(app_=="")
    {
        //printf("app_==""\n");
        return false;
    }
    SendAcknowledgement();
    SetPeerBandwidth();
    SetChunkSize();

    //应答
    AmfObjects objects;
    amf_encoder_.reset();
    //编码结果
    amf_encoder_.encodeString("_result",7);
    amf_encoder_.encodeNumber(amf_decoder_.getNumber());

    objects["fmsVer"] = AmfObject(std::string("FMS/4,5,0,297"));
    objects["capabilities"] = AmfObject(255.0);
    objects["mode"] = AmfObject(1.0);
    amf_encoder_.encodeObjects(objects);

    // 清空对象
    objects.clear();

    // 添加参数
    objects["level"] = AmfObject(std::string("status"));
    objects["code"] = AmfObject(std::string("NetConnection.Connect.Success"));
    objects["description"] = AmfObject(std::string("Connection succeeded"));
    objects["objectEncoding"] = AmfObject(0.0);
    amf_encoder_.encodeObjects(objects);




    SendInvokeMessage(RTMP_CHUNK_INVOKE_ID,amf_encoder_.data(),amf_encoder_.size());
    //printf("HandleConnect success\n");
    return true;
}

bool RtmpConnection::HandleCreateStream()
{
    //printf("HandleCreateStream\n");
    int stream_id=rtmp_chunk_->GetStreamId();
    AmfObjects objects;
    //结果
    amf_encoder_.reset();
    amf_encoder_.encodeString("_result",7);
    amf_encoder_.encodeNumber(amf_decoder_.getNumber());
    //需要填写一个空对象
    amf_encoder_.encodeObjects(objects);
    amf_encoder_.encodeNumber(stream_id);
    SendInvokeMessage(RTMP_CHUNK_INVOKE_ID,amf_encoder_.data(),amf_encoder_.size());
    stream_id_=stream_id;
    //printf("HandleCreateStream success\n");
    return true;
}

bool RtmpConnection::HandlePublish()
{

    auto server=rtmp_server_.lock();
    if(!server)
    {
        return false;

    }

    AmfObjects objects;
    amf_encoder_.reset();
    amf_encoder_.encodeString("onStatus",8);
    amf_encoder_.encodeNumber(0);
    amf_encoder_.encodeObjects(objects);
    bool is_error=false;
    //判断是否已经被推流
    if(server->HasPublisher(stream_path_))
    {
        is_error=true;
        objects["level"]=AmfObject(std::string("error"));
        objects["code"]=AmfObject(std::string("NetStream.Publish.BadName"));//说明当前流已经被推送
        objects["description"]=AmfObject(std::string("Stream already publishing."));
    }
    else if(connection_state_==START_PUBLISH)
    //状态是推流状态，也不能推
    {
        is_error=true;
        objects["level"]=AmfObject(std::string("error"));
        objects["code"]=AmfObject(std::string("NetStream.Publish.BadConnection"));//说明当前流已经被推送
        objects["description"]=AmfObject(std::string("Stream already publishing."));
    }
    //可以推送
    else
    {
        objects["level"]=AmfObject(std::string("status"));
        objects["code"]=AmfObject(std::string("NetStream.Publish.Start"));//说明当前流已经被推送
        objects["description"]=AmfObject(std::string("Start publishing."));

        //todo
        //添加session
        server->AddSession(stream_path_);
        rtmp_session_=server->GetSession(stream_path_);

        if(server)
        {
            server->NotifyEvent("publish.start",stream_path_);
        }
    }
    amf_encoder_.encodeObjects(objects);
    SendInvokeMessage(RTMP_CHUNK_INVOKE_ID,amf_encoder_.data(),amf_encoder_.size());
    if(is_error)
    {
        return false;
    }
    else
    {
        connection_state_=START_PUBLISH;
        is_publishing_=true;
    }

    auto session=rtmp_session_.lock();
    if(session)
    {
        session->AddSink(std::dynamic_pointer_cast<RtmpSink>(shared_from_this()));
    }

    return true;
}

bool RtmpConnection::HandlePlay()
{
    auto server=rtmp_server_.lock();
    if(!server)
    {
        return false;

    }


    AmfObjects objects;
    amf_encoder_.reset();
    //添加应答
    amf_encoder_.encodeString("onStatus",8);
    amf_encoder_.encodeNumber(0);
    objects["level"]=AmfObject(std::string("status"));
    objects["code"]=AmfObject(std::string("NetStream.Play.Reset"));
    objects["description"]=AmfObject(std::string("Resetting ond playing stream."));


    amf_encoder_.encodeObjects(objects);
    if(!SendInvokeMessage(RTMP_CHUNK_INVOKE_ID,amf_encoder_.data(),amf_encoder_.size()))
    {
       
        return false;
    }
    //再发送play
    objects.clear();
    amf_encoder_.reset();

    amf_encoder_.encodeString("onStatus",8);
    amf_encoder_.encodeNumber(0);

    objects["level"]=AmfObject(std::string("status"));
    objects["code"]=AmfObject(std::string("NetStream.Play.Start"));
    objects["description"]=AmfObject(std::string("Started playing."));

    amf_encoder_.encodeObjects(objects);

    if(!SendInvokeMessage(RTMP_CHUNK_INVOKE_ID,amf_encoder_.data(),amf_encoder_.size()))
    {
        
        return false;
    }

    //再通知客户端连线
    amf_encoder_.reset();

    amf_encoder_.encodeString("|RtmpSampleAccess",17);
    amf_encoder_.encodeBoolean(true);//允许读
    amf_encoder_.encodeBoolean(true);//允许写
    if(!this->SendNotifyMessage(RTMP_CHUNK_INVOKE_ID,amf_encoder_.data(),amf_encoder_.size()))
    {
        
        return false;
    }

    //更新状态
    connection_state_=START_PLAY;
    //todo 由session添加客户端

    rtmp_session_=server->GetSession(stream_path_);
    auto session=rtmp_session_.lock();
    if(session)
    {
        printf("sessin success\n");
        session->AddSink(std::dynamic_pointer_cast<RtmpSink>(shared_from_this()));
    }

    if(server)
    {
        printf("server success\n");
        server->NotifyEvent("Play.start",stream_path_);
    }

    return true;
}

bool RtmpConnection::HandleDeleteStream()
{
    auto server=rtmp_server_.lock();
    if(!server)
    {
        return false;

    }
    if(stream_path_!=""){
        //todo 由session移除会话
        auto session=rtmp_session_.lock();
        if(session)
        {
            auto conn=std::dynamic_pointer_cast<RtmpSink>(shared_from_this());
            GetTaskScheduler()->AddTimer([session,conn](){
                session->RemoveSink(conn);
                return false;
            },1);
            if(is_publishing_)
            {
                server->NotifyEvent("publish,stop",stream_path_);
            }
            else if(is_playing_){
                server->NotifyEvent("play.stop",stream_path_);
            }
        }
        is_playing_=false;
        is_publishing_=false;
        has_key_frame=false;
        rtmp_chunk_->Clear();
    }
    
    return false;
}

void RtmpConnection::SetPeerBandwidth()//将带宽设置进入rtmp_msg并且发送,控制消息
{
    std::shared_ptr<char> data(new char[5],std::default_delete<char[]>());
    WriteUint32BE(data.get(),peer_bandwidth_);
    data.get()[4]=2;//0 1 2动态限制
    RtmpMessage rtmp_msg;
    rtmp_msg.type_id=RTMP_BANDWIDTH_SIZE;
    rtmp_msg.playload=data;
    rtmp_msg.length=5;
    SendRtmpChunks(RTMP_CHUNK_CONTROL_ID,rtmp_msg);
}

void RtmpConnection::SendAcknowledgement()//将发送大小设置进入rtmp_msg,控制消息
{
    std::shared_ptr<char> data(new char[4],std::default_delete<char[]>());
    WriteUint32BE(data.get(),acknowledgement_size_);
    RtmpMessage rtmp_msg;
    rtmp_msg.type_id=RTMP_ACK_SIZE;
    rtmp_msg.playload=data;
    rtmp_msg.length=4;
    SendRtmpChunks(RTMP_CHUNK_CONTROL_ID,rtmp_msg);
}

void RtmpConnection::SetChunkSize()//将块大小设置进入rtmp_msg,控制消息
{
    rtmp_chunk_->SetOutChunkSize(max_chunk_size_);
    std::shared_ptr<char> data(new char[4],std::default_delete<char[]>());
    WriteUint32BE(data.get(),max_chunk_size_);
    RtmpMessage rtmp_msg;
    rtmp_msg.type_id=RTMP_SET_CHUNK_SIZE;
    rtmp_msg.playload=data;
    rtmp_msg.length=4;
    SendRtmpChunks(RTMP_CHUNK_CONTROL_ID,rtmp_msg);
}

bool RtmpConnection::SendInvokeMessage(uint32_t csid, std::shared_ptr<char> playload, uint32_t playload_size)
{
    if(this->IsClosed())
    {
        return false;

    }

    RtmpMessage rtmp_msg;
    rtmp_msg.type_id=RTMP_INVOKE;
    rtmp_msg.timestamp=0;
    rtmp_msg.stream_id=stream_id_;
    rtmp_msg.playload=playload;
    rtmp_msg.length=playload_size;
    SendRtmpChunks(csid,rtmp_msg);

    return true;
}

bool RtmpConnection::SendNotifyMessage(uint32_t csid, std::shared_ptr<char> playload, uint32_t playload_size)
{
    if(this->IsClosed())
    {
        return false;

    }

    RtmpMessage rtmp_msg;
    rtmp_msg.type_id=RTMP_NOTIFY;
    rtmp_msg.timestamp=0;
    rtmp_msg.stream_id=stream_id_;
    rtmp_msg.playload=playload;
    rtmp_msg.length=playload_size;
    SendRtmpChunks(csid,rtmp_msg);

    return true;
}

bool RtmpConnection::IsKeyFrame(std::shared_ptr<char> data, uint32_t size)
{
    uint8_t frame_type=(data.get()[0]>>4)&0x0f;
    uint8_t code_id=data.get()[0]&0x0f;
    return (frame_type==1 && code_id==RTMP_CODEC_ID_H264);
}

void RtmpConnection::SendRtmpChunks(uint32_t csid, RtmpMessage &rtmp_msg)//发送RTMP块
{
    uint32_t capacity=rtmp_msg.length+rtmp_msg.length/max_chunk_size_*5+1024;
    std::shared_ptr<char> buffer(new char[capacity],std::default_delete<char[]>());
    int size=rtmp_chunk_->CreateChunk(csid,rtmp_msg,buffer.get(),capacity);//创建块
    if(size>0){
        
        this->Send(buffer.get(),size);//发送块
    }
}

bool RtmpConnection::SendMetaData(AmfObjects metaData)
{
    if(this->IsClosed())
    {
        return false;

    }
    if(meta_data_.size()==0)
    {
        return false;
    }


    amf_encoder_.reset();

    amf_encoder_.encodeString("onMetaData",10);
    amf_encoder_.encodeECMA(meta_data_);

    if(!SendNotifyMessage(RTMP_CHUNK_DATA_ID,amf_encoder_.data(),amf_encoder_.size()))
    {
        return false;
    }


    return true;
}
bool RtmpConnection::SendMediaData(uint8_t type, uint64_t timestamp, std::shared_ptr<char> playload, uint32_t playload_size) 
{
    if(this->IsClosed())
    {
        printf("isClosed\n");
        return false;

    }
    if(playload_size==0)
    {
        printf("playload_size==0\n");
        return false;
    }

    is_playing_=true;
    if(type==RTMP_AVC_SEQUENCE_HANDER)
    {
        avc_sequence_header_=playload;
        avc_sequence_header_size_=playload_size;
    }
    else if(type==RTMP_AAC_SEQUENCE_HANDER)
    {
        aac_sequence_header_=playload;
        aac_sequence_header_size_=playload_size;
    }

    if(!has_key_frame && avc_sequence_header_size_>0 && (type!=RTMP_AVC_SEQUENCE_HANDER) && type!=RTMP_AAC_SEQUENCE_HANDER)
    //说明数据包既不是序列头，还没有收到关键帧
    {
        //开始判断是否为关键帧
        if(IsKeyFrame(playload,playload_size))
        {
            has_key_frame=true;
        }
        else
        {
            return true;
        }
    }
    //收到关键帧后，开始发送message
    RtmpMessage rtmp_msg;
    rtmp_msg._timestamp=timestamp;
    rtmp_msg.stream_id=stream_id_;
    rtmp_msg.playload=playload;
    rtmp_msg.length=playload_size;



    //还有msg类型
    if(type==RTMP_VIDEO || type==RTMP_AVC_SEQUENCE_HANDER)
    {
        rtmp_msg.type_id=RTMP_VIDEO;
        SendRtmpChunks(RTMP_CHUNK_VIDEO_ID,rtmp_msg);
    }
    
    else if(type==RTMP_AUDIO || type==RTMP_AAC_SEQUENCE_HANDER)
    {
        rtmp_msg.type_id=RTMP_AUDIO;
        SendRtmpChunks(RTMP_CHUNK_AUDIO_ID,rtmp_msg);
    }
    
    return true;
}