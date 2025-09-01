#pragma once
#include"TaskScheduler.h"
#include<unordered_map>
#include<iostream>
#include<sys/epoll.h>
#include<errno.h>
using namespace std;
class EpollTaskScheduler:public TaskScheduler
{
private:
    
public:
    EpollTaskScheduler(int id);
    virtual ~EpollTaskScheduler();
    void UpdateChannel(ChannelPtr channel) ;
	void RemoveChannel(ChannelPtr& channel) ;
	bool HandleEvent();

protected:
    void Update(int operation,ChannelPtr& Channel);
private:
    int epollfd_=-1;
    std::mutex mutex_;
    std::unordered_map<int,ChannelPtr> channels_;
};
