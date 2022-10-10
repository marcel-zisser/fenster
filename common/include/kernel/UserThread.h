#pragma once

#include "Thread.h"

class UserProcess;

class UserThread : public Thread {

public:

    typedef struct Info {
      UserThread* thread_;
      UserThread* joiner_;
      size_t retval_;
      bool valid_;

      explicit Info(UserThread* thread);
      bool setJoiner(UserThread* joiner);
    } Info;

    UserThread(const ustl::string& thread_name, size_t tid, FileSystemInfo *working_dir, UserProcess* user_process,
               void* start_routine = 0, uint32 terminal_number = 0);
    ~UserThread() override;
    void Run() override; // not used

    UserProcess *getUserProcess() const;
    void exit(size_t retval);

    private:
    UserProcess* user_process_;

};

