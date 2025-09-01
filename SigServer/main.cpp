#include<iostream>
#include"../EdoyunNet/EventLoop.h"
#include"SigServer.h"
using namespace std;
int main(){
    cout<<"hi"<<endl;
    int count=std::thread::hardware_concurrency();
    EventLoop loop(count);
    auto sig_server=SigServer::Create(&loop);

    if(!sig_server->Start("192.168.31.127",6539))
    {
        printf("sig server failed\n");
    }
    else{
        printf("sig server success\n");
    }
    getchar();
    cout<<"hi"<<endl;
    return 0;
}