#include"LoadBanceConnection.h"
#define TIMEOUT 60

LoadBanceConnection::LoadBanceConnection(std::shared_ptr<LoadBanceServer> loadbance_server, TaskScheduler* task_scheduler, int sockfd)
    : TcpConnection(task_scheduler, sockfd)
    , loadbance_server_(loadbance_server)
    , socket_(sockfd)
{
    this->SetReadCallback([this](std::shared_ptr<TcpConnection> conn, BufferReader& buffer) {
        return this->OnRead(buffer);
    });

    this->SetDisconnectCallback([this](std::shared_ptr<TcpConnection> conn) {
        this->Disconnection();
    });
}
LoadBanceConnection::~LoadBanceConnection()
{

}
bool LoadBanceConnection::OnRead(BufferReader& buffer)
{
    if(buffer.ReadableBytes()>0)
    {
        HandleMessage(buffer);
    }
    return true;
}
bool LoadBanceConnection::IsTimeout(uint64_t timestamp) // true 就是超时
{
    // 获取当前时间
    auto now = std::chrono::system_clock::now();
    auto nowTimestamp = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();

    // 计算差值
    uint64_t time = nowTimestamp - timestamp;
    return time > TIMEOUT;
}

void LoadBanceConnection::HandleMessage(BufferReader &buffer)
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
        HandleLogin(buffer);
        break;
    case SvrMinotor:
        HandleMinotorInfo(buffer);
        break;
    default:
        printf("cmd error\n");
        break;
    }
    buffer.Retrieve(head->len);
}

void LoadBanceConnection::HandleLogin(BufferReader& buffer)
{
    LoginReply_Info reply;
    Login_Info* info = (Login_Info*)buffer.Peek();
    if (IsTimeout(info->timestamp))
    {
        reply.cmd = ERROR;
 
    }
    else
    {
        // 获取ip和端口
        auto server = loadbance_server_.lock();
        if (server)
        {
            Monitor_body* minotor=server->GetMonitorInfo();//需要在GetMonitorInfo()里做一个资源算法分配
            reply.ip=minotor->ip;
            reply.port=minotor->port;

        }
        else{
            reply.cmd = ERROR;
            
        }

    }
    Send((const char*)&reply, reply.len);
}

void LoadBanceConnection::HandleMinotorInfo(BufferReader& buffer)
{
    // 处理心跳
    // 获取info
    Monitor_body* body = (Monitor_body*)buffer.Peek();
    auto server = loadbance_server_.lock();
    if (server)
    {
        server->UpdateMonitor(socket_, body);
    }
}

void LoadBanceConnection::Disconnection()
{

}