#include "Acceptor.h"

Acceptor::Acceptor(EventLoop *eventLoop):event_loop_(eventLoop),tcp_socket_(new TcpSocket())
{

}

Acceptor::~Acceptor()
{
}

int Acceptor::Listen(std::string ip, uint16_t port)
{
    if(tcp_socket_->GetSocket()>0){
        tcp_socket_->Close();
    }
    int fd=tcp_socket_->Create();
    channel_ptr_.reset(new Channel(fd));
    SocketUtil::SetNonBlock(fd);
    SocketUtil::SetReuseAddr(fd);
    SocketUtil::SetReusePort(fd);
    if(!tcp_socket_->Bind(ip,port)){
        printf("bind failed\n");
        return -1;
    }
    if(!tcp_socket_->Listen(1024)){
        printf("listen failed\n");
        return -2;
    }
    channel_ptr_->SetReadCallback([this](){this->OnAccept();});
    channel_ptr_->EnableReading();
    event_loop_->UpdateChannel(channel_ptr_);
    return 0;

}
void Acceptor::Close()
{
    if(tcp_socket_->GetSocket()>0){
        event_loop_->RemoveChannel(channel_ptr_);
        tcp_socket_->Close();
    }
}

void Acceptor::OnAccept()
{
    int fd=tcp_socket_->Accept();
    printf("fd:%d\n",fd);
    
    if(fd>0){
        if(new_connection_callback_ ){
            printf("new client\n");
            new_connection_callback_(fd);
        }
    }
}
