#pragma once
#include<cstdint>
#include"Timer.h"
#include"Channel.h"
#include<mutex>
#include<atomic>
class TaskScheduler 
{
public:
	TaskScheduler(int id=1);
	virtual ~TaskScheduler();

	void Start();
	void Stop();
	TimerId AddTimer(TimerEvent timerEvent, uint32_t msec);
	void RemoveTimer(TimerId timerId);

	virtual void UpdateChannel(ChannelPtr channel) { };
	virtual void RemoveChannel(ChannelPtr& channel) { };
	virtual bool HandleEvent() { return false; };
	inline int GetId()const{return id_;}
protected:
	std::atomic_bool is_shutdown_;
	std::mutex mutex_;
	TimerQueue timer_queue_;
private:
	int id_=0;
};
// class EpollTaskScheduler : public TaskScheduler
// {
// public:
// 	EpollTaskScheduler(int id = 0);
// 	virtual ~EpollTaskScheduler();
// 	void UpdateChannel(ChannelPtr channel);
// 	void RemoveChannel(ChannelPtr& channel);
// 	bool HandleEvent(int timeout);
// private:
// 	void Update(int operation, ChannelPtr& channel);
// 	int epollfd_ = -1;
// 	std::mutex mutex_;
// 	std::unordered_map<int, ChannelPtr> channels_;
// };