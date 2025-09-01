#pragma once
#include"../EdoyunNet/TcpServer.h"
#include"rtmp.h"
#include"RtmpSession.h"
#include"RtmpConnection.h"

class RtmpServer : public TcpServer, public Rtmp, public std::enable_shared_from_this<RtmpServer>
{
public:
	using EventCallback = std::function<void(std::string event_type, std::string stream_path)>;
    //创建服务器
	static std::shared_ptr<RtmpServer> Create(EventLoop* event_loop);//单例模式
    ~RtmpServer();
       
	void SetEventCallback(EventCallback event_cb);

private:
	friend class RtmpConnection;

	RtmpServer(EventLoop *event_loop);//单例模式，构造函数为私有
	void AddSession(std::string stream_path);//每个session由路径来区分
	void RemoveSession(std::string stream_path);//移除session

	RtmpSession::Ptr GetSession(std::string stream_path);//获取session
	bool HasSession(std::string stream_path);//是否有session
	bool HasPublisher(std::string stream_path);//是否有推流

	void NotifyEvent(std::string event_type, std::string stream_path);//打印日志

    virtual TcpConnection::Ptr OnConnect(int sockfd);//创建连接
    
	EventLoop *event_loop_;
    std::mutex mutex_;
    std::unordered_map<std::string, RtmpSession::Ptr> rtmp_sessions_; 
	std::vector<EventCallback> event_callbacks_;
}; 