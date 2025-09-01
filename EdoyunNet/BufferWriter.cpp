#include "BufferWriter.h"

BufferWriter::BufferWriter(int capacity):max_queue_length_(capacity)
{
}
//用 智能指针的形式 添加一段已有的内存数据到数据包队列。
bool BufferWriter::Append(std::shared_ptr<char> data, uint32_t size, uint32_t index)
{
    if(size<index){
        return false;
    }
    if(buffer_.size()>=max_queue_length_){
        return false;
    }
    Packet pkt={data,size,index};
    buffer_.emplace(std::move(pkt));
    return true;
}

bool BufferWriter::Append(const char *data, uint32_t size, uint32_t index)
{
   
    if(size<index){
        return false;
    }
    if(buffer_.size()>=max_queue_length_){
        return false;
    }
    Packet pkt;
    pkt.data.reset(new char[size+512],std::default_delete<char[]>());
    memcpy(pkt.data.get(),data,size);//把 data 指向的内存中 size 字节的数据，复制到 pkt.data 指向的内存中。
    pkt.size=size;
    pkt.writeIndex=index;
    buffer_.emplace(std::move(pkt));
    return true;
}

int BufferWriter::Send(int sockfd)
{
    int ret=0;
    int count=1;
    do{
        if(buffer_.empty()){
            return 0;
        }
        count-=1;
        Packet &pkt=buffer_.front();//循环从队列中取出包发送，每个包有自己的数据
        ret=send(sockfd,pkt.data.get()+pkt.writeIndex,pkt.size-pkt.writeIndex,0);
        if(ret>0){//发送成功
            pkt.writeIndex+=ret;//正在发送的这个包数据向后移动
            if(pkt.size==pkt.writeIndex){//如果这个包发送完了就退出循环
                count+=1;
                buffer_.pop();
            }
        }
        else if(ret<0){
            if(errno==EINTR||errno==EAGAIN){
                ret=0;
            }
        }
    }while(count>0);
    return ret;
}

void WriteUint32BE(char *p, uint32_t value)
{
    p[0]=value>>24;
    p[1]=value>>16;
    p[2]=value>>8;
    p[3]=value&0xff;
}

void WriteUint32LE(char *p, uint32_t value)
{
    p[3]=value>>24;
    p[2]=value>>16;
    p[1]=value>>8;
    p[0]=value&0xff;
}

void WriteUint24BE(char *p, uint32_t value)
{
    p[0]=value>>16;
    p[1]=value>>8;
    p[2]=value&0xff;
}

void WriteUint24LE(char *p, uint32_t value)
{
    p[0]=value&0xff;
    p[1]=value>>16;
    p[2]=value>>8;
}

void WriteUint16BE(char *p, uint32_t value)
{
    p[0]=value>>8;
    p[1]=value&0xff;
}

void WriteUint16LE(char *p, uint32_t value)
{
    p[0]=value&0xff;
    p[1]=value>>8;
    
}
