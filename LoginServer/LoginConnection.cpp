#include "LoginConnection.h"
#define TIMEOUT 60
LoginConnection::LoginConnection(TaskScheduler* scheduler, int socket)
    : TcpConnection(scheduler, socket)
{
    // 设置读取回调
    this->SetReadCallback([this](std::shared_ptr<TcpConnection> conn, BufferReader& buffer) {
        return this->OnRead(buffer);
    });
}

LoginConnection::~LoginConnection()
{
    Clear();
}
bool LoginConnection::OnRead(BufferReader& buffer)
{
    if (buffer.ReadableBytes() > 0)
    {
        HandleMessage(buffer);
    }
    return true;
}

void LoginConnection::HandleMessage(BufferReader& buffer)
{
    if (buffer.ReadableBytes() < sizeof(packet_head))
    {
        return;
    }

    packet_head* head = (packet_head*)buffer.Peek();
    if (buffer.ReadableBytes() < head->len)
    {
        return;
    }

    switch (head->cmd)
    {
    case Login:
        HandleLogin((packet_head*)buffer.Peek());
        break;
    case Register:
        HandleRegister((packet_head*)buffer.Peek());
        break;
    case Destory:
        HandleDestory((packet_head*)buffer.Peek());
        break;
    default:
        break;
    }

    // 更新 buffer
    buffer.Retrieve(head->len);

}
void LoginConnection::Clear()
{

}
void LoginConnection::HandleRegister(const packet_head* data)
{
    RegisterResult reply;

    // 我们需要判断用户是否已注册
    UserRegister* login = (UserRegister*)data;
    uint64_t time=login->timestamp;
    if(IsTimeout(time))
    {
        reply.resultCode=REQUEST_TIMEOUT;
    }
    else{
        std::string code = login->GetCode();

        // 通过数据库来看当前 code 是否存在
        MYSQL_ROW row = ORMManager::GetInstance()->UserLogin(code.c_str());

        if (row == NULL) // 未注册
        {
            ORMManager::GetInstance()->UserRegister(
                login->GetName().c_str(),
                login->GetCount().c_str(),
                login->GetPasswd().c_str(),
                login->GetCode().c_str(),
                "192.168.31.127"
            );
            reply.resultCode = S_OK;
        }
        else
        {
            reply.resultCode = ALREADY_REDISTERED;
        }
    }
    this->Send((const char*)&reply, reply.len);
}
bool LoginConnection::IsTimeout(uint64_t timestamp) // true 就是超时
{
    // 获取当前时间
    auto now = std::chrono::system_clock::now();
    auto nowTimestamp = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();

    // 计算差值
    uint64_t time = nowTimestamp - timestamp;
    return time > TIMEOUT;
}


void LoginConnection::HandleLogin(const packet_head* data)
{
    LoginResult reply;
    memset(&reply, 0, sizeof(LoginResult));
    reply.cmd=Login;
    reply.len=sizeof(LoginResult);
    UserLogin* login = (UserLogin*)data;
    uint64_t time = login->timestamp;

    if (IsTimeout(time))
    {
        reply.resultCode = REQUEST_TIMEOUT;
    }
    else
    {
        // 我们需要判断用户是否存在
        std::string code = login->GetCode();

        // 通过数据库来看 code 是否存在
        MYSQL_ROW row = ORMManager::GetInstance()->UserLogin(code.c_str());
        if (row == NULL) // 用户未注册
        {
            printf("用户未注册\n");
            reply.resultCode = SERVER_ERROR;
        }
        else
        {
            //判断用户是否已经登陆
            if(atoi(row[4]))
            {
                printf("用户登录\n");
                reply.resultCode=ALREADY_LOGIN;
            }
            else
            {
                printf("用户未登录\n");
                reply.resultCode = S_OK;
                reply.SetIP("192.168.31.127");
                reply.port = 6539;

                // 修改记录
                // 我们先获取当前用户消息
                // 获取当前时间
                auto now = std::chrono::system_clock::now();
                auto nowTimestamp = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();

                ORMManager::GetInstance()->insertClient(row[0], row[1], row[2], row[3], 1, nowTimestamp, "192.168.31.127");
            }
            
        }

    }
    this->Send((const char*)&reply, reply.len);
}
void LoginConnection::HandleDestory(const packet_head* data)
{
    // 注销
    UserDestory* destory = (UserDestory*)data;
    ORMManager::GetInstance()->UserDestroy(destory->GetCode().c_str());
}
