#pragma once

#include "Thread.h"
#include "UserProcess.h"

class UserThread : public Thread {

public:
    static const size_t PTHREAD_CANCEL_ENABLE;
    static const size_t PTHREAD_CANCEL_DISABLE;

    static const size_t PTHREAD_CANCEL_DEFERRED;
    static const size_t PTHREAD_CANCEL_ASYNCHRONOUS;

    UserThread(const ustl::string& thread_name, size_t tid, FileSystemInfo *working_dir, UserProcess* user_process,
               void* start_routine = 0, uint32 terminal_number = 0);
    ~UserThread() override;
    void Run() override; // not used

    UserProcess *getUserProcess() const;

    size_t requestCancelation();

    size_t getCancelState() const;
    void setCancelState(size_t cancelState);

    size_t getCancelType() const;
    void setCancelType(size_t cancelType);

private:
    UserProcess* user_process_;
    size_t cancel_state_;
    size_t cancel_type_;
    bool cancel_queued_;
};

