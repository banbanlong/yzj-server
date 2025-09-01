#ifndef TIMER
#define TIMER
#include<map>
#include<unordered_map>
#include<thread>
#include<cstdint>
#include<functional>
#include<chrono>
#include<memory>

typedef std::function<bool(void)> TimerEvent;
typedef uint32_t TimerId;

class Timer//表示一个单独的定时器（负责保存定时任务、时间间隔等信息）
{
public:
	Timer(const TimerEvent& event, uint32_t msec)
		: event_callback_(event)
		, interval_(msec)
	{
	}

	static void Sleep(uint32_t msec)//用来让当前线程睡眠（暂停）一段时间，时间单位是毫秒（ms）。
	{ 
		std::this_thread::sleep_for(std::chrono::milliseconds(msec));
	}
private:
	friend class TimerQueue;

	void SetNextTimeout(int64_t time_point)//设置下一次的触发时间（= 当前时间 + 间隔）
	{
		next_timeout_ = time_point + interval_;
	}

	int64_t getNextTimeout() const//获取下一次触发的时间
	{
		return next_timeout_;
	}
	TimerEvent event_callback_ = [] { return false; };
	uint32_t interval_ = 0;//偏移时间
	int64_t  next_timeout_ = 0;//下一次偏移时间
};

class TimerQueue//表示一个定时器队列管理器（用于添加、删除和触发多个定时器）
{
public:
	TimerId AddTimer(const TimerEvent& event, uint32_t msec);
	void RemoveTimer(TimerId timerId);
	void HandleTimerEvent();
private:
	int64_t GetTimeNow();
	std::unordered_map<TimerId, std::shared_ptr<Timer>> timers_;//哈希表，保存所有定时器，快速查找
	std::map<std::pair<int64_t, TimerId>, std::shared_ptr<Timer>> events_;//有序表，按照触发时间先后排序，方便定时处理
	uint32_t last_timer_id_ = 0;//最后分配的 ID，用来生成唯一 TimerId
};
#endif