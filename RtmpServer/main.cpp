#include<iostream>
#include"../EdoyunNet/EventLoop.h"
#include"RtmpServer.h"
using namespace std;
int main(){
    cout<<"hi"<<endl;
    int count=std::thread::hardware_concurrency();
    EventLoop loop(count);
    auto rtmp_server=RtmpServer::Create(&loop);
    rtmp_server->SetChunkSize(60000);
    rtmp_server->SetEventCallback([](std::string type,std::string stream_path){
        printf("[Event]%s,stream_path%s\n",type.c_str(),stream_path.c_str());
    });
    if(!rtmp_server->Start("192.168.31.127",1935))
    {
        printf("rtmp server failed\n");
    }
    else{
        printf("rtmp server success\n");
    }
    getchar();
    cout<<"hi"<<endl;
    return 0;
}