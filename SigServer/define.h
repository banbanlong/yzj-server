#pragma once
#include<cstdint>
#include<array>
#include<string>
//cmd命令
enum Cmd : uint16_t
{
    JOIN=5,                     //加入房间
    OBTAINSTREAM,             //创建流
    CREATESTREAM,             //获取流
    PLAYSTREAM,               //播放流
    DELETESTREAM,             //删除流
    STREAMSTATUS,             //流状态
    MOUSE,                    //鼠标
    MOUSEMOVE,                //鼠标移动
    KEY,                      //键盘
    WHEEL                     //滚轮
};

//应答
// enum ResultCode : uint16_t
// {
//     SUCESSFUL,    //成功
//     ERROR,
// 	USER_NO_JOIN, // 
// 	USER_JOINED,  //
// 	USER_CTRLOBJ, //      
// 	USER_BUSY,           
// 	USER_EXIT,
// 	USER_CLOSE,
// 	USER_ERROR,
// 	STREAM_ERROR,
// 	OPEARATE_ERROR,
// 	PLAY_ERROR
// };
enum ResultCode
{
    SUCESSFUL,    //成功
    ERROR,
    REQUEST_TIMEOUT,
    ALREADY_REDISTERED,
    USER_DISAPPEAR,
    ALREADY_LOGIN,
    VERFICATE_FAILED
};

//客户端状态
enum RoleState
{
    IDLE,  //空闲,说明客户端已经创建房间而且没有拉流和推流
    NONE,  //当前客户端没有创建房间
    CLOSE, //客户端断开连接
    PULLER,//客户端拉流模式
    PUSHER //客户端推流模式
};
#pragma pack(push, 1)  //需要1字节对齐
//包头
struct packet_head {
    packet_head()
        :len(-1)
        ,cmd(-1){}
    uint16_t len;
    uint16_t cmd;
};

//包体
//创建房间
struct Join_body : public packet_head
{
    Join_body()
        :packet_head()
    {
        cmd = JOIN;
        len = sizeof(Join_body);
        id.fill('\0');
    }
    void SetId(const std::string& str)
    {
        str.copy(id.data(),id.size(),0);
    }
    std::string GetId()
    {
        return std::string(id.data());
    }
    std::array<char, 10> id;
};

//创建房间应答
struct JoinReply_body : public packet_head
{
    JoinReply_body()
        :packet_head()
    {
        cmd = JOIN;
        len = sizeof(JoinReply_body);
        result = ERROR;//返回结果初始化
    }
    void SetCode(const ResultCode code)//设置返回结果
    {
        this->result = code;
    }
    ResultCode result;//返回结果
};


//获取流
struct ObtainStream_body : public packet_head
{
    ObtainStream_body()
        :packet_head()
    {
        cmd = OBTAINSTREAM;
        len = sizeof(ObtainStream_body);
        id.fill('\0');
    }
    void SetUuid(const std::string& str)
    {
        str.copy(id.data(),id.size(),0);
    }
    std::string GetUuid()
    {
        return std::string(id.data());
    }
    std::array<char, 10> id;
};

//获取流应答
struct ObtainStreamReplay_body : public packet_head
{
    ObtainStreamReplay_body()
        :packet_head()
    {
        cmd = OBTAINSTREAM;
        len = sizeof(ObtainStreamReplay_body);
        result=ERROR;
    }
    void SetCode(const ResultCode code)
    {
        this->result = code;
    }
    ResultCode result;
};

//创建流
struct CtreatStream_body : public packet_head
{
    CtreatStream_body()
        :packet_head()
    {
        cmd = CREATESTREAM;
        len = sizeof(CtreatStream_body);
    }
};

//创建流应答,返回流地址
struct CtreatStreamReplay_body : public packet_head
{
    CtreatStreamReplay_body()
        :packet_head()
    {
        cmd = CREATESTREAM;
        len = sizeof(CtreatStreamReplay_body);
        result=ERROR;
        streamAddr.fill('\0');
    }
    void SetStreamAddr(const std::string& addr)
    {
        addr.copy(streamAddr.data(),streamAddr.size(),0);
    }
    std::string GetStreamAddr()
    {
        return std::string(streamAddr.data());
    }
    void SetCode(const ResultCode code)
    {
        this->result = code;
    }
    ResultCode result;
    std::array<char, 70> streamAddr;
};


//播放流 提供播放流地址
struct PlayStream_body : public packet_head
{
    PlayStream_body()
        :packet_head()
    {
        cmd = PLAYSTREAM;
        len = sizeof(PlayStream_body);
        result = ERROR;
        streamAddr.fill('\0');
    }
    void SetCode(const ResultCode code)
    {
        this->result = code;
    }
    void SetStreamAddr(const std::string& addr)
    {
        addr.copy(streamAddr.data(),streamAddr.size(),0);
    }
    std::string GetStreamAddr()
    {
        return std::string(streamAddr.data());
    }
    ResultCode result;
    std::array<char, 70> streamAddr;
};

//播放流应答
struct PlayStreamReplay_body : public packet_head
{
    PlayStreamReplay_body()
        :packet_head()
    {
        cmd = PLAYSTREAM;
        len = sizeof(PlayStreamReplay_body);
        result = ERROR;
    }
    void SetCode(const ResultCode code)
    {
        this->result = code;
    }
    ResultCode result;
};

//删除流
struct DeleteStream_body : public packet_head
{
    DeleteStream_body()
        :packet_head()
    {
        cmd = DELETESTREAM;
        streamCount = -1;
        len = sizeof(DeleteStream_body);
    }
    void SetStreamCount(const int count)
    {
        streamCount = count;
    }
    int streamCount;//推流的时候，如果发现拉流数量为0，就需要停止流，如果流数量不为0，就说明还有客户端连接，不能停止推流
};


//鼠标
enum MouseType : uint8_t
{
    NoButton         = 0,
    LeftButton       = 1,
    RightButton      = 2,
    MiddleButton     = 4,
    XButton1         = 8,
    XButton2         = 16,
};

// 鼠标键盘按下还是松开
enum MouseKeyType : uint8_t
{
    PRESS,
    RELEASE
};

struct Key_Body : public packet_head
{
    Key_Body()
        :packet_head()
    {
        cmd = KEY;
        len = sizeof(Key_Body);
    }
    uint16_t  key;//键值
    MouseKeyType type;//类型
};

//滚轮
struct Wheel_Body : public packet_head
{
    Wheel_Body()
        :packet_head()
    {
        cmd = WHEEL;
        len = sizeof(Wheel_Body);
    }
    int8_t wheel;//值
};

//鼠标移动
struct MouseMove_Body : public packet_head
{
    MouseMove_Body()
        :packet_head()
    {
        cmd = MOUSEMOVE;
        len = sizeof(MouseMove_Body);
    }
    uint8_t xl_ratio;// X 左方向移动比例
    uint8_t xr_ratio; // X 右方向移动比例
    uint8_t yl_ratio;// Y 上方向移动比例
    uint8_t yr_ratio;// Y 下方向移动比例
};

//鼠标事件，按下，左键还是右键
struct Mouse_Body : public packet_head
{
    Mouse_Body()
        :packet_head()
    {
        cmd = MOUSE;
        len = sizeof(Mouse_Body);
    }
    MouseKeyType type;
    MouseType mouseButtons;
};
#pragma pack(pop)