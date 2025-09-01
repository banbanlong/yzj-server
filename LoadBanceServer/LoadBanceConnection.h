#pragma once
#include"../EdoyunNet/TcpConnection.h"
#include"LoadBanceServer.h"
#include<chrono>
#include"../EdoyunNet/BufferReader.h"
#include <cstdio> 
#include <cstdint> 
class LoadBanceServer;
class LoadBanceConnection : public TcpConnection
{
public:
    LoadBanceConnection(std::shared_ptr<LoadBanceServer> loadbance_server, TaskScheduler* task_scheduler, int sockfd);
    ~LoadBanceConnection();

protected:
    void Disconnection(); 
    bool OnRead(BufferReader& buffer);
    bool IsTimeout(uint64_t timestamp);
    void HandleMessage(BufferReader& buffer);
    void HandleLogin(BufferReader& buffer);
    void HandleMinotorInfo(BufferReader& buffer);

private:
    int socket_;
    std::weak_ptr<LoadBanceServer> loadbance_server_;
};
