#include "TcpConnection.h"

TcpConnection::TcpConnection(TaskScheduler *task_scheduler, int sockfd):task_scheduler_(task_scheduler),
read_buffer_(new BufferReader()),
write_buffer_(new BufferWriter(500)),
channel_(new Channel(sockfd))
{
    is_closed_=false;

    //task_scheduler->AddTimer([this](){char buffer[] = "你好，这时服务器";this->Send(buffer,sizeof(buffer)); return true;},1000);



    channel_->SetReadCallback([this](){this->HandleRead();});
    channel_->SetWriteCallback([this](){this->HandleWrite();});
    channel_->SetCloseCallback([this](){this->HandleClose();});
    channel_->SetErrorCallback([this](){this->HandleError();});

    //设置套接字属性
    SocketUtil::SetNonBlock(sockfd);
    SocketUtil::SetSendBufSize(sockfd,100*1024);
    SocketUtil::SetKeepAlive(sockfd);

    channel_->EnableReading();
    task_scheduler_->UpdateChannel(channel_);
}

TcpConnection::~TcpConnection()
{
    int fd=channel_->GetSocket();
    if(fd>0){
        close(fd);
    }
}

void TcpConnection::Send(std::shared_ptr<char> data, uint32_t size)
{
    if(!is_closed_){
        mutex_.lock();
        write_buffer_->Append(data,size);
        mutex_.unlock();
        this->HandleWrite();
    }
}

void TcpConnection::Send(const char *data, uint32_t size)
{
    if(!is_closed_){
        mutex_.lock();
        write_buffer_->Append(data,size);
        mutex_.unlock();
        this->HandleWrite();
    }
}

void TcpConnection::Disconnect()
{
    std::lock_guard<std::mutex> lock(mutex_);
    this->Close();
}

void TcpConnection::HandleRead()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if(is_closed_){
            return;
        }
        int ret=read_buffer_->Read(channel_->GetSocket());
        if(ret<0){
            this->Close();
            return;
        }//这个锁会释放
    }
    if(read_cb_){
        bool ret=read_cb_(shared_from_this(),*read_buffer_);
        if(!ret){
            std::lock_guard<std::mutex> lock(mutex_);
            this->Close();
        }


    }
}

void TcpConnection::HandleWrite()
{
    if(is_closed_){
        return;
    }
    //获取锁
    if(!mutex_.try_lock())
    {
        return;
    }
    int ret=0;
    bool empty=false;
    do{
        ret=write_buffer_->Send(channel_->GetSocket());
        if(ret<0){
            this->Close();
            mutex_.unlock();
            return;
        }
        empty=write_buffer_->IsEmpty();

    }while(0);
    if(empty){
        if(channel_->IsWriting()){
            channel_->DisableWriting();
            task_scheduler_->UpdateChannel(channel_);
        }
    }
    else if(!channel_->IsWriting()){
        channel_->EnableWriting();
        task_scheduler_->UpdateChannel(channel_);
    }
    mutex_.unlock();
}

void TcpConnection::HandleClose()
{
    std::lock_guard<std::mutex> lock(mutex_);
    this->Close();
}

void TcpConnection::HandleError()
{
    std::lock_guard<std::mutex> lock(mutex_);
    this->Close();
}
void TcpConnection::Close()
{
    if(!is_closed_){
        is_closed_=true;
        task_scheduler_->RemoveChannel(channel_);
        if(close_cb_){
            close_cb_(shared_from_this());
        }
        if(disconnect_cb_){
            disconnect_cb_(shared_from_this());
        }
    }
}