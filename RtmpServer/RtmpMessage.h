#pragma once
#include<cstdint>
#include<memory>

struct RtmpMessageHeader
{
    uint8_t timestamp[3];//时间戳，占3个字节，用于同步播放音视频帧
    uint8_t length[3];//消息数据长度，3个字节，表示实际发送消息数据的长度
    uint8_t type_id;//数据类型，3个字节，表示实际发送消息数据的类型，1，2，3，5，6为控制协议信息，8为音频，9为视频
    uint8_t stream_id[4];//小端存储，4个字节，与basic header的csid一样，表示信息流id
};
struct RtmpMessage//表示一个完整的 RTMP 消息（结构化数据），包括额外的辅助字段和处理逻辑
{
    uint32_t timestamp=0;
    uint32_t length=0;
    uint8_t type_id=0;
    uint16_t stream_id=0;
    uint32_t extend_timestamp=0;

    uint64_t _timestamp=0;// 解码后用于排序的真实时间戳
    uint8_t codeid=0;

    uint8_t csid=0;
    uint32_t index=0; // 当前已接收字节数（用于分片接收时统计）
    std::shared_ptr<char> playload=nullptr;// 实际消息数据，动态分配的缓冲区

    void Clear(){//如果之前设置了 length（即将要接收的消息体长度），就重新分配一块内存保存消息体数据。
        index=0;
        timestamp=0;
        extend_timestamp=0;
        if(length>0){
            playload.reset(new char[length],std::default_delete<char[]>());

        }
    }

    bool IsCompleted() const{//判断一个 RTMP 消息是否接收完成。
        if(index==length&&length>0&&playload!=nullptr){
            return true;
        }
        return false;
    }

};

