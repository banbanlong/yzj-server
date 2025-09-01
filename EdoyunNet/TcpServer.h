#pragma once
#include<memory>
#include<string>
#include<unordered_map>
#include"TcpConnection.h"
#include"TcpSocket.h"
#include"EventLoop.h"
#include"Acceptor.h"
class EventLoop;
class Acceptor;

class TcpServer
{
public:	
	TcpServer(EventLoop* event_loop);
	virtual ~TcpServer();  

	virtual bool Start(std::string ip, uint16_t port);
	virtual void Stop();

	std::string GetIPAddress() const
	{ return ip_; }

	uint16_t GetPort() const 
	{ return port_; }

protected:
	virtual TcpConnection::Ptr OnConnect(int sockfd);
	virtual void AddConnection(int sockfd, TcpConnection::Ptr tcp_conn);
	virtual void RemoveConnection(int sockfd);

	EventLoop* event_loop_;
	uint16_t port_;
	std::string ip_;
	std::unique_ptr<Acceptor> acceptor_; 
	bool is_started_;
	std::unordered_map<int, TcpConnection::Ptr> connections_;
};