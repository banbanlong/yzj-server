#pragma once
#include"../EdoyunNet/TcpConnection.h"
#include"amf.h"
#include"RtmpSink.h"
#include"RtmpChunk.h"
#include"RtmpHandshake.h"
#include"rtmp.h"
#include"RtmpServer.h"
#include"RtmpSession.h"
class RtmpServer;
class RtmpSession;
class RtmpConnection : public TcpConnection, public RtmpSink//业务层实现
{
public:    
	enum ConnectionState //连接状态
	{
		HANDSHAKE,//握手
		START_CONNECT,//开始连接
		START_CREATE_STREAM,//开始创建流
		START_DELETE_STREAM,//删除流
		START_PLAY,//开始拉流
		START_PUBLISH,//推送
	}; 
	
	RtmpConnection(std::shared_ptr<RtmpServer> rtmp_server,TaskScheduler *scheduler, int sockfd);
    virtual ~RtmpConnection();

	virtual bool IsPlayer() override 
	{ return connection_state_ == START_PLAY; }

	virtual bool IsPublisher() override
    { return connection_state_ == START_PUBLISH; }
    
	virtual bool IsPlaying() override
	{ return is_playing_; }

	virtual bool IsPublishing() override
	{ return is_publishing_; }

	virtual uint32_t GetId() override
	{ return (uint32_t)this->GetSocket(); }

private:
    RtmpConnection(TaskScheduler *scheduler, int sockfd,Rtmp* rtmp);
    bool OnRead(BufferReader& buffer);//读数据
    void OnClose();

    bool HandleChunk(BufferReader& buffer);
    bool HandleMessage(RtmpMessage& rtmp_msg);
    bool HandleInvoke(RtmpMessage& rtmp_msg); //处理调用消息
    bool HandleNotify(RtmpMessage& rtmp_msg);//处理通知消息
    bool HandleVideo(RtmpMessage& rtmp_msg);//处理视频消息
    bool HandleAudio(RtmpMessage& rtmp_msg);//处理音频消息


    bool HandleConnect();//处理Rtmp连接
    bool HandleCreateStream();
    bool HandlePublish();
    bool HandlePlay();
    bool HandleDeleteStream();

    void SetPeerBandwidth();
    void SendAcknowledgement();//发送接收大小
    void SetChunkSize();

    bool SendInvokeMessage(uint32_t csid, std::shared_ptr<char> payload, uint32_t payload_size);//发送调用消息
    bool SendNotifyMessage(uint32_t csid, std::shared_ptr<char> payload, uint32_t payload_size);//发送通知消息
    bool IsKeyFrame(std::shared_ptr<char> data,uint32_t size);
    void SendRtmpChunks(uint32_t csid, RtmpMessage& rtmp_msg);//发送Rtmp块数据

	virtual bool SendMetaData(AmfObjects metaData) override;
	virtual bool SendMediaData(uint8_t type, uint64_t timestamp, std::shared_ptr<char> payload, uint32_t payload_size) override;
	
	std::shared_ptr<RtmpHandshake> handshake_;//握手对象
	std::shared_ptr<RtmpChunk> rtmp_chunk_;//分片存储
	ConnectionState connection_state_;

    std::weak_ptr<RtmpServer> rtmp_server_;
    std::weak_ptr<RtmpSession> rtmp_session_;


	uint32_t peer_bandwidth_ = 5000000;//本身带宽
	uint32_t acknowledgement_size_ = 5000000;//接收响应
	uint32_t max_chunk_size_ = 128;//块大小
	uint32_t stream_id_ = 0;//流id

	AmfObjects meta_data_;//amf对象
	AmfDecoder amf_decoder_;//解码器
	AmfEncoder amf_encoder_;//编码器

	bool is_playing_ = false;//是否拉流
	bool is_publishing_ = false;//是否推流
	

    std::string app_;
    std::string stream_name_;//流名称
    std::string stream_path_;//流路径

    bool has_key_frame=false;

	std::shared_ptr<char> avc_sequence_header_;//元数据头
	std::shared_ptr<char> aac_sequence_header_;
	uint32_t avc_sequence_header_size_ = 0;//元数据头大小
	uint32_t aac_sequence_header_size_ = 0;
};