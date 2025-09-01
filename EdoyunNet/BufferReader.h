#pragma once
#include<vector>
#include<cstdint>
#include<string>
#include"TcpSocket.h"

uint32_t ReadUint32BE(char* data);//大端
uint32_t ReadUint32LE(char* data);//小端
uint32_t ReadUint24BE(char* data);//大端
uint32_t ReadUint24LE(char* data);//小端
uint16_t ReadUint16BE(char* data);//大端
uint16_t ReadUint16LE(char* data);//小端


class BufferReader
{
public:	
	BufferReader(uint32_t initial_size = 2048);//初始化缓冲区
	virtual ~BufferReader();

	uint32_t ReadableBytes() const//可读大小
	{ return (uint32_t)(writer_index_ - reader_index_); }

	uint32_t WritableBytes() const//可写大小
	{  return (uint32_t)(buffer_.size() - writer_index_); }

	char* Peek() //可读位置
	{ return Begin() + reader_index_; }

	const char* Peek() const//可读位置
	{ return Begin() + reader_index_; }
	void RetrieveAll()  { //重置
		writer_index_ = 0; 
		reader_index_ = 0; 
	}
	void Retrieve(size_t len) {//更新读缓冲
		if (len <= ReadableBytes()) {
			reader_index_ += len;
			if(reader_index_ == writer_index_) {
				reader_index_ = 0;
				writer_index_ = 0;
			}
		}
		else {
			RetrieveAll();//重置
		}
	}
	int Read(int sockfd);//读到我们设置的缓冲区
	uint32_t ReadAll(std::string& data);//从我们的缓冲区读出来，读到外面去做业务
	uint32_t Size() const //返回缓冲区大小
	{ return (uint32_t)buffer_.size(); }
private:
	char* Begin() 
    {return buffer_.data();}//返回首元素地址

	const char* Begin() const
	{ return buffer_.data(); }

	char* beginWrite()
	{ return Begin() + writer_index_; }

	const char* BeginWrite() const
	{ return Begin() + writer_index_; }

	std::vector<char> buffer_;
	size_t reader_index_ = 0;
	size_t writer_index_ = 0;
	static const uint32_t MAX_BYTES_PER_READ = 409600;
	static const uint32_t MAX_BUFFER_SIZE = 1024 * 100000;
};