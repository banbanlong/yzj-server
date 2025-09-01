#include<iostream>
#include"EventLoop.h"
#include"TcpServer.h"
using namespace std;
int main(int argc, char* argv[]) {
    
    uint32_t count=std::thread::hardware_concurrency();
    EventLoop loop(count);
    TcpServer* server=new TcpServer(&loop);
    server->Start("192.168.245.128",5489);
    getchar();
    server->Stop();
    cout<<"server terminate"<<endl;

    return 0;
}
