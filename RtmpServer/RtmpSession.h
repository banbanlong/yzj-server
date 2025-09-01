#pragma once
#include<memory>
#include<mutex>
#include"amf.h"
#include"RtmpSink.h"
#include"rtmp.h"

class RtmpConnection;
class RtmpSession//用于管理一个 RTMP 会话中的多个客户端（包括推流者和观看者），以及存储和转发音视频的序列头信息
{
public:
	using Ptr = std::shared_ptr<RtmpSession>;

	RtmpSession();
	virtual ~RtmpSession();
	
	void SetAvcSequenceHeader(std::shared_ptr<char> avcSequenceHeader, uint32_t avcSequenceHeaderSize)//设置视频源数据
	{
		std::lock_guard<std::mutex> lock(mutex_);
		avc_sequence_header_ = avcSequenceHeader;
		avc_sequence_header_size_ = avcSequenceHeaderSize;
	}
	
	void SetAacSequenceHeader(std::shared_ptr<char> aacSequenceHeader, uint32_t aacSequenceHeaderSize)//设置音频源数据
	{
		std::lock_guard<std::mutex> lock(mutex_);
		aac_sequence_header_ = aacSequenceHeader;
		aac_sequence_header_size_ = aacSequenceHeaderSize;
	}

	void AddSink(std::shared_ptr<RtmpSink> sink);//添加客户端,将一个 RtmpSink （客户端连接）加入会话。
	void RemoveSink(std::shared_ptr<RtmpSink> sink);//移除客户端,从会话中移除某个客户端。
	int  GetClients();//返回有多少人在直播间，包括客户端与主播
	void SendMetaData(AmfObjects& metaData);//继承RtmpSink的，发送消息，通知后面的数据为元数据
	void SendMediaData(uint8_t type, uint64_t timestamp, std::shared_ptr<char> data, uint32_t size);//继承RtmpSink的，发送消息
    //获取推流对象
    std::shared_ptr<RtmpConnection> GetPublisher();
private:    
    std::mutex mutex_;
	
    bool has_publisher_ = false;//是否有推流器
	std::weak_ptr<RtmpSink> publisher_;//推流器指针
    std::unordered_map<int, std::weak_ptr<RtmpSink>> rtmp_sinks_;//管理客户端接入与移除

	std::shared_ptr<char> avc_sequence_header_;//视频信息
	std::shared_ptr<char> aac_sequence_header_;//音频信息
	uint32_t avc_sequence_header_size_ = 0;//视频长度
	uint32_t aac_sequence_header_size_ = 0;//音频长度
};