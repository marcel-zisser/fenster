#pragma once

#include "Thread.h"

class UserProcess;

class UserThread : public Thread {

public:
    UserThread(const ustl::string& thread_name, size_t tid, FileSystemInfo *working_dir, UserProcess* user_process,
               void* start_routine = 0, uint32 terminal_number = 0);
    ~UserThread() override;
    void Run() override; // not used

    UserProcess *getUserProcess() const;
    void exit(size_t retval);
    bool setJoiner(UserThread* joiner);
    UserThread* getJoiner() { return joiner_; }

    private:
    UserProcess* user_process_;
    UserThread* joiner_;
};

