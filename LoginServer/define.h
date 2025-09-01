#pragma once
#include<cstdint>
#include<string>
#include<array>
#include<sys/sysinfo.h>
#pragma pack(push, 1)  //需要1字节对齐
enum Cmd : uint16_t
{
	SvrMinotor,//资源监控 
	ERROR,
    Login,
    Register,
    Destory,
};

struct packet_head {
    packet_head()
        :len(-1)
        , cmd(-1) {}
    uint16_t len;
    uint16_t cmd;
};
enum ResultCode
{
    S_OK = 0,
    SERVER_ERROR,
    REQUEST_TIMEOUT,
    ALREADY_REDISTERED,
    USER_DISAPPEAR,
    ALREADY_LOGIN,
    VERFICATE_FAILED  
};


struct UserRegister : public packet_head
{
    UserRegister() : packet_head()
    {
        cmd = Register;
        len=sizeof(UserRegister);
    }
    void SetCode(const std::string& str)
    {
        str.copy(code.data(), code.size(), 0);
    }

    std::string GetCode()
    {
        return std::string(code.data());
    }
    void SetName(const std::string& str)
    {
        str.copy(name.data(), name.size(), 0);
    }

    std::string GetName()
    {
        return std::string(name.data());
    }

    void SetCount(const std::string& str)
    {
        str.copy(count.data(), count.size(), 0);
    }

    std::string GetCount()
    {
        return std::string(count.data());
    }

    void SetPasswd(const std::string& str)
    {
        str.copy(passwd.data(), passwd.size(), 0);
    }

    std::string GetPasswd()
    {
        return std::string(passwd.data());
    }

    std::array<char, 20> name;
    std::array<char, 20> code;
    std::array<char, 12> count;
    std::array<char, 20> passwd;
    uint64_t timestamp;
};


struct RegisterResult : public packet_head
{
    RegisterResult():packet_head()
    {
        cmd=Register;
        len=sizeof(RegisterResult);
    }
    ResultCode resultCode;
};

struct LoginResult : public packet_head
{
    LoginResult():packet_head()
    {
        cmd=Login;
        len=sizeof(LoginResult);
    }
    void SetIP(const std::string& str)
    {
        str.copy(ctrSvrIP.data(), ctrSvrIP.size(), 0);
    }

    std::string GetIP()
    {
        return std::string(ctrSvrIP.data());
    }
    ResultCode resultCode;
    uint16_t port;
    std::array<char, 16> ctrSvrIP;
};



struct UserLogin : public packet_head
{
    UserLogin() : packet_head()
    {
        cmd=Login;
        len=sizeof(UserLogin);
    }
    void SetCode(const std::string& str)
    {
        str.copy(code.data(), code.size(), 0);
    }

    std::string GetCode()
    {
        return std::string(code.data());
    }

    void SetCount(const std::string& str)
    {
        str.copy(count.data(), count.size(), 0);
    }

    std::string GetCount()
    {
        return std::string(count.data());
    }

    void SetPasswd(const std::string& str)
    {
        str.copy(passwd.data(), passwd.size(), 0);
    }

    std::string GetPasswd()
    {
        return std::string(passwd.data());
    }

    std::array<char, 20> code;
    std::array<char, 12> count;
    std::array<char, 33> passwd;//md5
    uint64_t timestamp;
};
struct UserDestory : public packet_head
{
    UserDestory() : packet_head()
    {
        cmd=Destory;
        len=sizeof(UserDestory);
    }
    void SetCode(const std::string& str)
    {
        str.copy(code.data(), code.size(), 0);
    }

    std::string GetCode()
    {
        return std::string(code.data());
    }

    std::array<char, 20> code;

};

struct Monitor_body : public packet_head {
    Monitor_body()
        :packet_head()
    {
        cmd = SvrMinotor;
        len = sizeof(Monitor_body);
        ip.fill('\0');
    }
    void SetIp(const std::string& str)
    {
        str.copy(ip.data(), ip.size(), 0);
    }
    std::string GetIp()
    {
        return std::string(ip.data());
    }
    uint8_t mem;
    std::array<char, 16> ip;
	uint16_t port;
};

#pragma pack(pop)