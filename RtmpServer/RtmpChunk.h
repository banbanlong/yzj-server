#pragma once
#include"../EdoyunNet/BufferReader.h"
#include"../EdoyunNet/BufferWriter.h"
#include"RtmpMessage.h"
#include<map>
#include<string.h>
class RtmpChunk
{
public:
	enum State
	{
		PARSE_HEADER,
		PARSE_BODY,
	};

	RtmpChunk();
	virtual ~RtmpChunk();

	int Parse(BufferReader& in_buffer, RtmpMessage& out_rtmp_msg);//主解析入口，接收原始字节流并试图构造出完整的 RTMP Message

	int CreateChunk(uint32_t csid, RtmpMessage& rtmp_msg, char* buf, uint32_t buf_size);//用于将一个 RtmpMessage 转换为符合 RTMP 协议格式的 Chunk 字节流（用于发送）

	void SetInChunkSize(uint32_t in_chunk_size)
	{ in_chunk_size_ = in_chunk_size;
        printf("in_chunk_size_:%d\n",in_chunk_size_);
    }

	void SetOutChunkSize(uint32_t out_chunk_size)
	{ out_chunk_size_ = out_chunk_size; }

	void Clear() 
	{ rtmp_messages_.clear(); }

	int GetStreamId() const
	{ return stream_id_; }

private:
	int ParseChunkHeader(BufferReader& buffer);
	int ParseChunkBody(BufferReader& buffer);
	int CreateBasicHeader(uint8_t fmt, uint32_t csid, char* buf);
	int CreateMessageHeader(uint8_t fmt, RtmpMessage& rtmp_msg, char* buf);

	State state_;
	int chunk_stream_id_ = 0;
	static int stream_id_;// 静态，全局的 stream ID
	uint32_t in_chunk_size_ = 128;// 对端发送过来的 Chunk 大小限制（默认128字节）
	uint32_t out_chunk_size_ = 128;// 本端生成 Chunk 时的分片大小
	std::map<int, RtmpMessage> rtmp_messages_;//这是一个临时缓冲区，key 是 Chunk Stream ID（csid），value 是该通道上的未完成消息。


	const int kChunkMessageHeaderLen[4] = { 11, 7, 3, 0 };//RTMP 协议中 不同格式（fmt）的 Chunk 消息头长度
};