#include "TcpSocket.h"

void SocketUtil::SetNonBlock(int sockfd)//设置非阻塞
{   
    int flag=fcntl(sockfd,F_GETFL,0);//先获取属性，再设置属性
    fcntl(sockfd,F_SETFL,flag | O_NONBLOCK);
}

void SocketUtil::SetBlock(int sockfd)//设置阻塞
{
    int flag=fcntl(sockfd,F_GETFL,0);
    fcntl(sockfd,F_SETFL,flag & (~O_NONBLOCK));
}

void SocketUtil::SetReuseAddr(int sockfd)//地址重用
{
    int on=1;
    setsockopt(sockfd,SOL_SOCKET,SO_REUSEADDR,(const void*)&on,sizeof(on));
}

void SocketUtil::SetReusePort(int sockfd)//端口重用
{
    int on=1;
    setsockopt(sockfd,SOL_SOCKET,SO_REUSEPORT,(const void*)&on,sizeof(on));
}

void SocketUtil::SetKeepAlive(int sockfd)//tcp保活
{
    int on=1;
    setsockopt(sockfd,SOL_SOCKET,SO_KEEPALIVE,(const void*)&on,sizeof(on));
}

void SocketUtil::SetSendBufSize(int sockfd, int size)//发送缓冲区大小
{

    setsockopt(sockfd,SOL_SOCKET,SO_SNDBUF,(const void*)&size,sizeof(size));
}

void SocketUtil::SetRecvBufSize(int sockfd, int size)//接收缓冲区大小
{

    setsockopt(sockfd,SOL_SOCKET,SO_RCVBUF,(const void*)&size,sizeof(size));
}

TcpSocket::TcpSocket()
{
}

TcpSocket::~TcpSocket()
{
}

int TcpSocket::Create()
{
    sockfd_=::socket(AF_INET,SOCK_STREAM,0);
    return sockfd_;
}

bool TcpSocket::Bind(std::string ip, short port)
{
    if(sockfd_==-1){
        return false;
    }
    struct sockaddr_in addr={0};
    addr.sin_family=AF_INET;
    addr.sin_addr.s_addr=inet_addr(ip.c_str());
    addr.sin_port=htons(port);

    if(bind(sockfd_,(struct sockaddr*)&addr,sizeof(addr))==-1){
        return false;

    }
    return true;
    
}

bool TcpSocket::Listen(int backlog)
{
    if(sockfd_==-1){
        return false;
    }
    if(listen(sockfd_,backlog)==-1){
        return false;
    }
    return true;
}

int TcpSocket::Accept()
{
    struct sockaddr_in addr={0};
    socklen_t addrlen=sizeof(addr);
    return accept(sockfd_,(struct sockaddr*)&addr,&addrlen);
}

void TcpSocket::Close()
{
    if(sockfd_==-1){
        close(sockfd_);
        sockfd_=-1;
    }
}

void TcpSocket::ShutdownWrite()
{
    if(sockfd_==-1){
        shutdown(sockfd_,SHUT_WR);
        sockfd_=-1;
    }
}
