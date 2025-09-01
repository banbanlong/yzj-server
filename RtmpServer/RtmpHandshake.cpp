#include "RtmpHandshake.h"

RtmpHandshake::RtmpHandshake(State state)
{
    handshake_state_=state;
}

RtmpHandshake::~RtmpHandshake()
{
}
//根据in_buffer中的东西，另外一端发来的，准备自己需要回应的到res_buf中，并且设置握手状态
int RtmpHandshake::Parse(BufferReader &in_buffer, char *res_buf, uint32_t res_buf_size)
{
    uint8_t* buf=(uint8_t*)in_buffer.Peek();
    uint32_t buf_size=in_buffer.ReadableBytes();
    uint32_t pos=0;
    uint32_t res_size=0;
    std::random_device rd;
    if(handshake_state_==HANDSHAKE_S0S1S2)//服务器传回s0s1s2由客户端处理
    {
        printf("服务器传回s0s1s2由客户端处理\n");
        if(buf_size<(1+1536+1536)){//当前可读的不够s0s1s2的长度，返回
            return res_size;
        }

        if(buf[0]!=3){//版本号不对
            return -1;
        }
        pos+=1+1536+1536;
        res_size=1536;//需要发送的数据大小
        //准备C2发送
        memcpy(res_buf,buf+1,1536);//我们将s1传回去，c2就是s1的copy
        handshake_state_=HANDSHAKE_COMPLETE;
    }
    else if(handshake_state_==HANDSHAKE_C0C1)//客户端发来C0C1由服务端处理
    {
        printf("客户端发来C0C1由服务端处理\n");
        if(buf_size<1+1536)//c0c1，//当前可读的不够c0c1的长度，返回
        {
            return res_size;
        }
        else{
            if(buf[0]!=3){//版本号不对
                return -1;
            }
            pos+=1537;
            res_size=1+1536+1536;
            memset(res_buf,0,res_size);//返回S0S1S2
            res_buf[0]=3;//s0

            char*p = res_buf;p+=9;//准备s1
            for(int i=0;i<1528;i++){
                *p++=rd();

            }
            memcpy(p,buf+1,1536);//将c1赋值到s2
            handshake_state_=HANDSHAKE_C2;
        }
    }
    else if(handshake_state_==HANDSHAKE_C2)//服务器处理C2
    {
        printf("服务器处理C2\n");
        if(buf_size<1536)//c2不完整
        {
            return res_size;
        }
        else{
            pos+=1536;
            handshake_state_=HANDSHAKE_COMPLETE;
            printf("握手完成\n");
        }
    }
    in_buffer.Retrieve(pos);
    return res_size;

}

int RtmpHandshake::BuildC0C1(char *buf, uint32_t buf_size)//客户端需要创建C0C1
{
    printf("客户端需要创建C0C1\n");
    uint32_t size=1+1536;//c0c1，c0一个字节，表示rtmp版本，c1 1536个字节，表示4字节的时间戳，4字节的0，1528字节的随机数
    memset(buf,0,size);
    buf[0]=3;//版本为3
    std::random_device rd;
    uint8_t* p=(uint8_t*)buf;p+=9;//加9的原因是到随机数
    for(int i=0;i<1528;i++){
        *p++=rd();

    }
    return size;
}
