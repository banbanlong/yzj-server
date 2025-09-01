#include "RtmpChunk.h"
int RtmpChunk::stream_id_=0;
RtmpChunk::RtmpChunk()
{
    state_=PARSE_HEADER;
    chunk_stream_id_=-1;
    ++stream_id_;//每个对象拥有唯一 stream_id_
}

RtmpChunk::~RtmpChunk()
{
}
//该函数持续从网络接收的数据中解析 RTMP chunk。

//如果拼凑成了一个完整的 RtmpMessage，就通过 out_rtmp_msg 返回。

//否则会等待更多数据到来，继续拼接消息。
int RtmpChunk::Parse(BufferReader &in_buffer, RtmpMessage &out_rtmp_msg)
{
    //printf("开始解析消息\n");
    int ret=0;
    if(!in_buffer.ReadableBytes()){
        //printf("!in_buffer.ReadableBytes()\n");
        return 0;
    }
    if(state_==PARSE_HEADER){
        //printf("开始解析头\n");
        ret=ParseChunkHeader(in_buffer);
    }
    else{
        //printf("开始解析身体\n");
        ret=ParseChunkBody(in_buffer);
        if(ret>0 && chunk_stream_id_>=0)//解析成功
        {
            //printf("解析身体成功\n");
            auto& rtmp_msg=rtmp_messages_[chunk_stream_id_];
            if(rtmp_msg.index==rtmp_msg.length){//说明message是完整的
                {
                    if(rtmp_msg.timestamp>-0xffffff){
                        rtmp_msg._timestamp+=rtmp_msg.extend_timestamp;
                    }
                    else{
                        rtmp_msg._timestamp+=rtmp_msg.timestamp;

                    }
                    out_rtmp_msg=rtmp_msg;
                    chunk_stream_id_=-1;
                    rtmp_msg.Clear();
                }
            }
        }
    }

    return ret;
}
//将一条 RTMP 消息（RtmpMessage）打包成多个 chunk，写入指定的内存 buffer 中（buf），返回写入字节数。
int RtmpChunk::CreateChunk(uint32_t csid, RtmpMessage &rtmp_msg, char *buf, uint32_t buf_size)
{
    uint32_t buf_offset=0,playload_offset=0;//跟踪当前写入的位置,记录 payload 拷贝进度
    uint32_t capacity=rtmp_msg.length+rtmp_msg.length/out_chunk_size_*5;//估算打包后 chunk 总大小（加上 chunk header，估每 chunk 头部 5 字节）
    if(buf_size<capacity){
        return -1;//确保输出 buffer 足够大。
    }
    buf_offset+=CreateBasicHeader(0,csid,buf+buf_offset);
    buf_offset+=CreateMessageHeader(0,rtmp_msg,buf+buf_offset);
    if(rtmp_msg._timestamp>=0xffffff){
        WriteUint32BE((char*)buf+buf_offset,(uint32_t)rtmp_msg.extend_timestamp);
        buf_offset+=4;
    }
    while(rtmp_msg.length>0){//把 payload 一段段拷贝，每段不超过 out_chunk_size_
        if(rtmp_msg.length>out_chunk_size_){
            memcpy(buf+buf_offset,rtmp_msg.playload.get()+playload_offset,out_chunk_size_);
            playload_offset+=out_chunk_size_;
            buf_offset+=out_chunk_size_;
            rtmp_msg.length-=out_chunk_size_;

            buf_offset+=CreateBasicHeader(3,csid,buf+buf_offset);
            if(rtmp_msg._timestamp>=0xffffff){
                WriteUint32BE(buf+buf_offset,(uint32_t)rtmp_msg.extend_timestamp);
                buf_offset+=4;
            }
        }
        else{//最后一个包
            memcpy(buf+buf_offset,rtmp_msg.playload.get()+playload_offset,rtmp_msg.length);
            buf_offset+=rtmp_msg.length;
            rtmp_msg.length=0;
            break;
        }
    }
    return buf_offset;
}

int RtmpChunk::ParseChunkHeader(BufferReader &buffer)
{
    uint32_t bytes_used=0;
    uint8_t* buf=(uint8_t*)buffer.Peek();// 查看当前 buffer 数据头部
    uint32_t buf_size=buffer.ReadableBytes();// 剩余可读字节

    uint8_t flags=buf[bytes_used];// 读取第一个字节
    uint8_t fmt=(flags>>6);// 高两位：fmt
    if(fmt>=4){//fmt 0-3
        return -1;
    }
    bytes_used+=1;
    uint8_t csid=flags & 0x3f; // 低6位：csid（chunk stream id）一字节版本
    if(csid==0)//2字节版本
    {
        if(buf_size<(bytes_used+2)){
            return 0;
        }
        csid+=buf[bytes_used]+64;
        bytes_used+=1;
    }
    else if(csid==1){//3字节版本
        if(buf_size<(bytes_used+3)){
            return 0;
        }
        csid+=buf[bytes_used+1]*255+buf[bytes_used]+64;
        bytes_used+=2;
    }

    uint32_t header_len=kChunkMessageHeaderLen[fmt];//根据fmt确定消息头长度
    if(buf_size<(header_len+bytes_used)){
        return 0;
    }
    RtmpMessageHeader header;
    memset(&header,0,sizeof(RtmpMessageHeader));
    memcpy(&header,buf+bytes_used,header_len);
    bytes_used+=header_len;
    auto& rtmp_msg=rtmp_messages_[csid];//维护的消息表 rtmp_messages_ 中找到对应 csid 的消息
    chunk_stream_id_=rtmp_msg.csid=csid;
    if(fmt==0 || fmt==1){//表示如果当前 chunk 的 header 是类型 0 或 1，那么它包含了消息长度和 type ID。
        uint32_t length=ReadUint24BE((char*)header.length);
        if(rtmp_msg.length!=length||!rtmp_msg.playload){
            rtmp_msg.length=length;
            rtmp_msg.playload.reset(new char[rtmp_msg.length],std::default_delete<char[]>());
        }
        rtmp_msg.index=0;
        rtmp_msg.type_id=header.type_id;
    }
    if(fmt==0){//只有fmt0才有流id
        rtmp_msg.stream_id=ReadUint32LE((char*)header.stream_id);
    }

    //开始处理时间戳
    uint32_t timestamp=ReadUint24BE((char*)header.timestamp);
    uint32_t extend_timestamp=0;
    if(timestamp>=0xffffff || rtmp_msg.timestamp>=0xffffff){
        if(buf_size<(bytes_used+4)){
            return 0;
        }
        extend_timestamp=ReadUint32BE((char*)buf+bytes_used);
        bytes_used+=4;
    }

    if(rtmp_msg.index==0){//意思是当前这个 chunk 是这个 RTMP message 的第一个分片。我们只在第一个分片时初始化时间戳，后续片段不需要再算 timestamp。
        if(fmt==0){
            rtmp_msg._timestamp=0;
            rtmp_msg.timestamp=timestamp;
            rtmp_msg.extend_timestamp=extend_timestamp;
        }
        else{
            if(rtmp_msg.timestamp>=0xffffff){// 如果之前的 timestamp 达到 0xFFFFFF，使用的是 扩展时间戳，所以我们继续加上新的 extend timestamp，保证时间延续性。
                rtmp_msg.extend_timestamp+=extend_timestamp;
            }
            else{//普通情况，直接在之前的基础上加上本次的 timestamp。
                rtmp_msg.timestamp+=timestamp;
            }
        }
    }
    state_=PARSE_BODY;
    buffer.Retrieve(bytes_used);
    return bytes_used;


}

int RtmpChunk::ParseChunkBody(BufferReader &buffer)
{
    uint32_t bytes_used=0;
    uint8_t* buf=(uint8_t*)buffer.Peek();
    uint32_t buf_size=buffer.ReadableBytes();
    if(chunk_stream_id_<0)//块头解析失败
    {
        //printf("chunk_stream_id_<0\n");
        return -1;
    }
    auto& rtmp_msg=rtmp_messages_[chunk_stream_id_];
    uint32_t chunk_size=rtmp_msg.length-rtmp_msg.index;
    if(chunk_size>in_chunk_size_){
        chunk_size=in_chunk_size_;
    }
    if(buf_size<(chunk_size+bytes_used)){
        //printf("buf_size<(chunk_size+bytes_used\n");
        return 0;

    }
    if(rtmp_msg.index+chunk_size>rtmp_msg.length){
        //printf("rtmp_msg.index+chunk_size>rtmp_msg.length\n");
        return -1;
    }
    memcpy(rtmp_msg.playload.get()+rtmp_msg.index,buf+bytes_used,chunk_size);
    bytes_used+=chunk_size;
    rtmp_msg.index+=chunk_size;

    if(rtmp_msg.index>=rtmp_msg.length || rtmp_msg.index%in_chunk_size_==0){
        state_=PARSE_HEADER;
    }
    buffer.Retrieve(bytes_used);
    return bytes_used;
}

int RtmpChunk::CreateBasicHeader(uint8_t fmt, uint32_t csid, char *buf)
{
    int len=0;
    if(csid>=64+255){//说明basic头占3字节
        buf[len++]=(fmt<<6) | 1;
        buf[len++]=(csid-64)&0xff;
        buf[len++]=((csid-64)>>8)&0xff;
    }
    else if(csid>=64){//占两个字节
        buf[len++]=(fmt<<6) | 0;
        buf[len++]=(csid-64)&0xff;
    }
    else{//一个字节
        buf[len++]=(fmt<<6) | csid;
    }
    return len;
}

int RtmpChunk::CreateMessageHeader(uint8_t fmt, RtmpMessage &rtmp_msg, char *buf)
{
    int len=0;
    if(fmt<=2){
        if(rtmp_msg._timestamp<0xffffff){
            WriteUint24BE((char*)buf,(uint32_t)rtmp_msg._timestamp);
        }
        else{
            WriteUint24BE((char*)buf,0xffffff);
        }
        len+=3;
    }
    if(fmt<=1){

        WriteUint24BE((char*)buf+len,rtmp_msg.length);
        len+=3;
        buf[len++]=rtmp_msg.type_id;
    }
    if(fmt==0){

        WriteUint32LE((char*)buf+len,rtmp_msg.stream_id);
        len+=4;

    }
    return len;
}
