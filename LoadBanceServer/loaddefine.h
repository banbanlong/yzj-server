#pragma once
#include<cstdint>
#include<array>
#include<string>
#include"../LoginServer/define.h"
#pragma pack(push, 1)  //需要1字节对齐

struct Login_Info : public packet_head//登录
{
    Login_Info()
        : packet_head()
    {
        cmd = Login;
        len = sizeof(Login_Info);
    }
    uint64_t timestamp;
};

struct LoginReply_Info : public packet_head//登录应答
{
    LoginReply_Info()
        : packet_head()
    {
        cmd = Login;
        len = sizeof(LoginReply_Info);
        ip.fill('\0');
        port=-1;
    }

    void SetIp(const std::string& str)
    {
        str.copy(ip.data(), ip.size(), 0);
    }

    std::string GetIp()
    {
        return std::string(ip.data());
    }

    std::array<char, 16> ip;
    uint16_t port;
};


typedef std::pair<int,Monitor_body*> MinotorPair;

struct CmpByValue
{
    bool operator()(const MinotorPair& l,const MinotorPair& r)
    {
        return l.second->mem<r.second->mem;//从小到大排序
    }
};


#pragma pack(pop)