#pragma once
#include<cstdint>
#include"Timer.h"
#include<memory>
#include"TaskScheduler.h"
#include<vector>
#include <thread>
#include "EpollTaskScheduler.h"

class EventLoop 
{
public:
	EventLoop(const EventLoop&) = delete;
	EventLoop &operator = (const EventLoop&) = delete; 
	EventLoop(uint32_t num_threads =1);
	virtual ~EventLoop();

	std::shared_ptr<TaskScheduler> GetTaskScheduler();//获取反应堆的指针数组
	TimerId AddTimer(TimerEvent timerEvent, uint32_t msec);//添加定时事件
	void RemoveTimer(TimerId timerId);	//移除定时事件
	void UpdateChannel(ChannelPtr channel);
	void RemoveChannel(ChannelPtr& channel);
	void Loop();
	void Quit();
private:
	uint32_t num_threads_ = 1;//线程数
	uint32_t index_ = 1;//索引
	std::vector<std::shared_ptr<TaskScheduler>> task_schedulers_;//管理反应堆的指针数组
	std::vector<std::shared_ptr<std::thread>> threads_;//管理线程的指针数组
};