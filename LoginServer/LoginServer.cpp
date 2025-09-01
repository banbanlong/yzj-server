#include "LoginServer.h"

std::shared_ptr<LoginServer> LoginServer::Create(EventLoop* eventloop)
{
    std::shared_ptr<LoginServer> server(new LoginServer(eventloop));
    return server;
}

LoginServer::LoginServer(EventLoop* eventloop)
    : TcpServer(eventloop)
    , loop_(eventloop)
    , client_(nullptr)
{
    client_.reset(new TcpClient());
    client_->Create();
    if(client_->Connect("192.168.31.127",8523))
    {
        id_=loop_->AddTimer([this](){
            client_->getMonitorInfo();
            return true;
        },1000);
    }
}

LoginServer::~LoginServer()
{
}
TcpConnection::Ptr LoginServer::OnConnect(int socket)
{
    return std::make_shared<LoginConnection>(loop_->GetTaskScheduler().get(), socket);
}
