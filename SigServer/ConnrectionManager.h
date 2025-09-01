#pragma once
#include<unordered_map>
#include<memory>
#include<mutex>
#include"../EdoyunNet/TcpConnection.h"

class ConnectManage
{
public:
    static ConnectManage *getInstance();
    ~ConnectManage();
    ConnectManage(const ConnectManage &) = delete;//单例模式
    ConnectManage &operator=(const ConnectManage &) = delete;//单例模式
public: 
    void AddConn(const std::string &idefy, const TcpConnection::Ptr &conn);//通过id标识符
    void RmvConn(const std::string &idefy);
    TcpConnection::Ptr QueryConn(const std::string &idefy);//通过id获取连接器
    u_int64_t Size()const{return connMaps_.size();}
private:
    void Close();
    ConnectManage();//单例模式
    std::mutex mutex_;
    static std::unique_ptr<ConnectManage> instance_;
    std::unordered_map<std::string, TcpConnection::Ptr> connMaps_; // idefy - streams
};