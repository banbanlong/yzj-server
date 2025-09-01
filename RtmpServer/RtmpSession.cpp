#include "RtmpSession.h"

#include "RtmpConnection.h"  // ✅ 加这一行：确保 dynamic_cast 有完整定义

RtmpSession::RtmpSession()
{
}

RtmpSession::~RtmpSession()
{
}

void RtmpSession::AddSink(std::shared_ptr<RtmpSink> sink)
{
    std::lock_guard<std::mutex> lock(mutex_);
    rtmp_sinks_[sink->GetId()]=sink;
    if(sink->IsPublisher())//如果是主播，说明这个直播间刚刚建立，没有设置源数据
    {
        avc_sequence_header_=nullptr;
        aac_sequence_header_=nullptr;
        avc_sequence_header_size_=0;
        aac_sequence_header_size_=0;
        has_publisher_=true;
        publisher_=sink;
    }
    printf("addsink success\n");
    return;
}

void RtmpSession::RemoveSink(std::shared_ptr<RtmpSink> sink)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if(sink->IsPublisher())//如果是主播，说明这个直播间刚刚建立，没有设置源数据
    {
        avc_sequence_header_=nullptr;
        aac_sequence_header_=nullptr;
        avc_sequence_header_size_=0;
        aac_sequence_header_size_=0;
        has_publisher_=false;
     
    }
    rtmp_sinks_.erase(sink->GetId());
}

int RtmpSession::GetClients()
{
    std::lock_guard<std::mutex> lock(mutex_);
    int clients=0;
    for(auto iter:rtmp_sinks_){
        auto conn=iter.second.lock();//使用 weak_ptr 需要先 lock() 成 shared_ptr 来确认对象是否有效。
        if(conn!=nullptr){
            clients+=1;
        }
    }
    return clients;
}

void RtmpSession::SendMetaData(AmfObjects &metaData)
{
    std::lock_guard<std::mutex> lock(mutex_);
    for(auto iter=rtmp_sinks_.begin();iter!=rtmp_sinks_.end();){
        
        auto conn=iter->second.lock();
        if(!conn){ // 指针无效，客户端已经断开
            rtmp_sinks_.erase(iter++);//防止迭代器失效
        }
        else{
            //只发给观众
            if(conn->IsPlayer()){
                printf("有客户端\n");
                bool suc=conn->SendMetaData(metaData);//注意这两个不是同一个SendMetaData
                printf("SendMetaData :%d\n",suc);
            }
            iter++;
        }
    }

}

void RtmpSession::SendMediaData(uint8_t type, uint64_t timestamp, std::shared_ptr<char> data, uint32_t size)
{
    std::lock_guard<std::mutex> lock(mutex_);
    //再来发媒体数据
    for(auto iter=rtmp_sinks_.begin();iter!=rtmp_sinks_.end();){
        auto conn=iter->second.lock();
        if(conn==nullptr){
            rtmp_sinks_.erase(iter++);
        }
        else{
            //在线用户 观看中（发送音视频） 刚进直播间（发送元数据再发送音视频数据）
            if(conn->IsPlayer()){
                if(!conn->IsPlaying()){
                    /*
                  这个地方写反了，  本来是RTMP_AVC_SEQUENCE_HANDER在前面   RTMP_AAC_SEQUENCE_HANDER在后面  我调整这个顺序就好了
                    先发音频 后发视频
                    */
                    bool suc=conn->SendMediaData(RTMP_AAC_SEQUENCE_HANDER,timestamp,aac_sequence_header_,aac_sequence_header_size_);//音频元数据
                   printf("发送音频元数据 :%d\n",suc);
                    suc=conn->SendMediaData(RTMP_AVC_SEQUENCE_HANDER,timestamp,avc_sequence_header_,avc_sequence_header_size_);//视频元数据
                    printf("发送视频元数据 :%d\n",suc);
                }
                //观看中
             
                bool suc=conn->SendMediaData(type,timestamp,data,size);
                printf("SendMediaData :%d\n",suc);
            }
            iter++;
            
        }
    }
}

std::shared_ptr<RtmpConnection> RtmpSession::GetPublisher()
{
    std::lock_guard<std::mutex> lock(mutex_);
    auto publisher=publisher_.lock();
    if(publisher){
        return std::dynamic_pointer_cast<RtmpConnection>(publisher);
    }
    return nullptr;
}
