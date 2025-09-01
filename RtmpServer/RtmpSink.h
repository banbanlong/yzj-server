#pragma once
#include<cstdint>
#include<memory>
#include"amf.h"
class RtmpSink//“接口类”，为 RTMP 推流/拉流系统的“接收对象”提供了统一的行为规范。
{
public: 
	RtmpSink() {};
	virtual ~RtmpSink() {};

	virtual bool SendMetaData(AmfObjects metaData) { return true; };//表示发送元数据（如视频分辨率、帧率、编码方式等 AMF 格式的键值对）。
	virtual bool SendMediaData(uint8_t type, uint64_t timestamp, std::shared_ptr<char> payload, uint32_t payload_size) = 0;//负责发送媒体数据包（音频、视频或数据）
	virtual bool IsPlayer() { return false; }//是否客户
	virtual bool IsPublisher() { return false; };//是否主播
	virtual bool IsPlaying() { return false; } //是否正在播放
	virtual bool IsPublishing() { return false; };//是否正在推流
	virtual uint32_t GetId() = 0;//每个客户端的表示
};