#pragma once
#include"Channel.h"
#include<functional>
#include<memory>
#include"TcpSocket.h"
#include"EventLoop.h"
typedef std::function<void(int)> NewConnectionCallback;

class EventLoop;

class Acceptor
{
public:	
	Acceptor(EventLoop* eventLoop);
	virtual ~Acceptor();

	void SetNewConnectionCallback(const NewConnectionCallback& cb)
	{ new_connection_callback_ = cb; }

	int  Listen(std::string ip, uint16_t port);
	void Close();

private:
	void OnAccept();
	EventLoop* event_loop_ = nullptr;
	ChannelPtr channel_ptr_;
	std::unique_ptr<TcpSocket> tcp_socket_;
	NewConnectionCallback new_connection_callback_;
};