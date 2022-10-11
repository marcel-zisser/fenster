#pragma once

#include "Thread.h"
#include "UserProcess.h"

class UserThread : public Thread {

public:
    UserThread(const ustl::string& thread_name, size_t tid, FileSystemInfo *working_dir, UserProcess* user_process,
               void* start_routine = 0, void* arg = 0, void* pthread_wrapper = 0, uint32 terminal_number = 0);
    ~UserThread() override;
    void Run() override; // not used

    UserProcess *getUserProcess() const;

private:
    UserProcess* user_process_;

};

