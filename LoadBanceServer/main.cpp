#include<stdio.h>
#include"LoadBanceServer.h"
#include"../LoginServer/LoginServer.h"
#include"../EdoyunNet/EventLoop.h"
//8523
//启动负载和登陆服务器
int main()
{
    EventLoop loop(2);
    std::shared_ptr<LoginServer> loginServer=nullptr;
    auto loadServer = LoadBanceServer::Create(&loop);
    
    if (loadServer->Start("192.168.31.127", 8523))
    {
        printf("LoadBanceServer start succefful\n");
        loginServer = LoginServer::Create(&loop);

        if (loginServer->Start("192.168.31.127", 9867))
        {
            printf("loadServer start succefful\n");
        }
    }
    getchar();
    return 0;
}
