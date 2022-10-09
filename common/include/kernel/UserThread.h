#pragma once

#include "Thread.h"
#include "UserProcess.h"

class UserThread : public Thread {

public:
    UserThread(const ustl::string& thread_name, FileSystemInfo *working_dir, UserProcess* user_process,
               uint32 terminal_number = 0, void* start_routine = 0);
    ~UserThread() override;
    void Run() override; // not used

    UserProcess *getUserProcess() const;

private:
    UserProcess* user_process_;

};

