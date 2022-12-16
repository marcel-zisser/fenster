//
// Created by marcel on 04.12.22.
//
#pragma once

#include "Thread.h"
#include "Condition.h"
#include "Mutex.h"
#include "ulist.h"

class OOMKiller : public Thread
{
  public:
    static OOMKiller *instance();

    void addKeepAliveProcess(size_t pid);

    ustl::list<size_t> &getKeepAliveList();

    Mutex &getOomKillerLock();
    Condition &getOomKillerStart();
    Condition &getOomKillerDone();

  private:
    OOMKiller();
    virtual ~OOMKiller();
    virtual void kill();
    virtual void Run();

    static OOMKiller *instance_;

    ustl::list<size_t> keep_alive_list_;

    Mutex oom_killer_lock_;
    Condition oom_killer_start_;
    Condition oom_killer_done_;

};