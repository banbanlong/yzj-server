#include "ConnrectionManager.h"
std::unique_ptr<ConnectManage> ConnectManage::instance_=nullptr;

ConnectManage::ConnectManage()
{

}
ConnectManage *ConnectManage::getInstance()
{
    static std::once_flag flag;
    std::call_once(flag,[&](){
        instance_.reset(new ConnectManage());//只会创建一次
    });
    return instance_.get();
}

ConnectManage::~ConnectManage()
{
    Close();
}

void ConnectManage::AddConn(const std::string &idefy, const TcpConnection::Ptr &conn)
{
    if(idefy.empty())
    {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    auto it=connMaps_.find(idefy);
    if(it==connMaps_.end())//说明连接器未加入
    {
        connMaps_.emplace(idefy,conn);
    }
}

void ConnectManage::RmvConn(const std::string &idefy)
{
    if(idefy.empty())
    {
        return;
    }
    std::lock_guard<std::mutex> lock(mutex_);
    auto it=connMaps_.find(idefy);
    if(it!=connMaps_.end())//说明连接器查询到
    {
        connMaps_.erase(idefy);
    }
}

TcpConnection::Ptr ConnectManage::QueryConn(const std::string &idefy)
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto it=connMaps_.find(idefy);
    if(it!=connMaps_.end())//说明连接器查询到
    {
        return it->second;
    }
    return nullptr;
    
}
void ConnectManage::Close()
{
    connMaps_.clear();
}
