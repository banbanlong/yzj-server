#pragma once
#include<queue>
#include<cstdint>
#include<string.h>
#include<memory>
#include"TcpSocket.h"
#include<errno.h>
void WriteUint32BE(char* p,uint32_t value);//大端
void WriteUint32LE(char* p,uint32_t value);//小端
void WriteUint24BE(char* p,uint32_t value);//大端
void WriteUint24LE(char* p,uint32_t value);//小端
void WriteUint16BE(char* p,uint32_t value);//大端
void WriteUint16LE(char* p,uint32_t value);//小端
class BufferWriter
{
public:
	BufferWriter(int capacity = kMaxQueueLength);
	~BufferWriter() {}

	bool Append(std::shared_ptr<char> data, uint32_t size, uint32_t index=0);//向缓冲区追加一段数据
	bool Append(const char* data, uint32_t size, uint32_t index=0);
	int Send(int sockfd);//通过 Send() 发送缓冲区中的数据

	bool IsEmpty() const 
	{ return buffer_.empty(); }

	bool IsFull() const 
	{ return ((int)buffer_.size() >= max_queue_length_ ? true : false); }

	uint32_t Size() const 
	{ return (uint32_t)buffer_.size(); }
	
private:
	typedef struct 
	{
		std::shared_ptr<char> data;
		uint32_t size;
		uint32_t writeIndex;
	} Packet;

	std::queue<Packet> buffer_;  		
	int max_queue_length_ = 0;
	 
	static const int kMaxQueueLength = 10000;
};