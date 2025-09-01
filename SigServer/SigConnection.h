#pragma once
#include<map>
#include<vector>
#include"define.h"
#include<cstdint>
#include"../EdoyunNet/TcpConnection.h"
#include"ConnrectionManager.h"
#include<algorithm>
class SigConnection : public TcpConnection
{
public:
    SigConnection(TaskScheduler* scheduler, int socket);
    ~SigConnection();
public:
    bool IsAlive()//是否存活
    {
        return state_!=CLOSE;
    }
    bool IsNoJion()//是否已经加入房间
    {
        return state_==NONE;
    }
    bool IsIdle()//是否空闲.
    {
        return state_==IDLE;
    }
    bool IsBusy() //是否忙碌
    {
        return (state_==PUSHER || state_==PULLER);
    }
    void DisConnected();//断开连接
    void AddCustom(const std::string& code);//添加客户端
    void RmoveCustom(const std::string& code);//移除客户端
    RoleState GetRoleState() { return state_; }//获取状态
    std::string GetCode() const { return code_; }//获取标识符
    std::string GetStreamAddr() const { return streamAddr_; }//获取流地址
protected:
    bool OnRead(BufferReader& buffer);//处理读消息
    void HandleMessage(BufferReader& buffer);//处理消息
    void Clear();
private:
    void HandleJoin(const packet_head* data);//处理创建房间消息
    void HandleObtainStream(const packet_head* data);//处理获取流消息
    void HandleCreateStream(const packet_head* data);//处理创建流消息
    void HandleDeleteStream(const packet_head* data);//处理删除流消息
    void HandleOtherMessage(const packet_head* data);//处理其他消息
private: 
    void DoObtainStream(const packet_head* data);//获取流
    void DoCreateStream(const packet_head* data);//创建流
private:
    RoleState state_;//当前状态
    std::string code_;//标识符
    std::string streamAddr_;//流地址
    TcpConnection::Ptr conn_ = nullptr;//连接器
    std::vector<std::string> objectCodes_;//客户端集合
};