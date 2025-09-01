#include"EventLoop.h"
EventLoop::EventLoop(uint32_t num_threads):index_(1),num_threads_(num_threads)
{
    this->Loop();
}

EventLoop::~EventLoop()
{
    this->Quit();
}
std::shared_ptr<TaskScheduler> EventLoop::GetTaskScheduler() //获取反应堆的指针数组
{
    if(task_schedulers_.size()==1){
        return task_schedulers_.at(0);//返回第一个就行
    }
    else{//按照索引给
        auto task_schduler=task_schedulers_.at(index_);
        index_++;
        if(index_>=task_schedulers_.size()){
            index_=0;
        }
        return task_schduler;
    }
    return nullptr;
}
TimerId EventLoop::AddTimer(TimerEvent timerEvent, uint32_t msec)//添加定时事件
{
    if(task_schedulers_.size()>0){//当前vector中有反应堆,将定时任务分配给反应堆
        return task_schedulers_[0]->AddTimer(timerEvent,msec);
    }
    return 0;
}
void EventLoop::RemoveTimer(TimerId timerId)
{
    if(task_schedulers_.size()>0){
        return task_schedulers_[0]->RemoveTimer(timerId);
    }

}
void EventLoop::UpdateChannel(ChannelPtr channel)
{
    if(task_schedulers_.size()>0){
        return task_schedulers_[0]->UpdateChannel(channel);
    }
}
void EventLoop::RemoveChannel(ChannelPtr& channel)
{
    if(task_schedulers_.size()>0){
        return task_schedulers_[0]->RemoveChannel(channel);
    }
}

void EventLoop::Loop()
{
    if(!task_schedulers_.empty()){//已经有反应器了
        return;
    }
    for(uint32_t n=0;n<num_threads_;n++){//小于线程数量
        std::shared_ptr<TaskScheduler> task_schduler_ptr(new EpollTaskScheduler(n));//创建一个TaskScheduler，初始化指针
        task_schedulers_.push_back(task_schduler_ptr);//添加进去
        std::shared_ptr<std::thread> thread(new std::thread(&TaskScheduler::Start,task_schduler_ptr.get()));//创建线程
        thread->native_handle();
        threads_.push_back(thread);
    }
}
void EventLoop::Quit()
{
    for(auto iter: task_schedulers_){//停止反应堆
        iter->Stop();
    }
    for(auto iter: threads_){//停止线程
        if(iter->joinable()){
            iter->join();
        }
    }
    task_schedulers_.clear();
    threads_.clear();
}