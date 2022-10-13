#pragma once

#include "Thread.h"

class UserProcess;

enum class CancelState {CANCEL_DISABLE = 0, CANCEL_ENABLE = 1};
enum class CancelType {CANCEL_ASYNCHRONOUS = 0, CANCEL_DEFERRED = 1};

class UserThread : public Thread {

public:
    UserThread(const ustl::string& thread_name, size_t tid, FileSystemInfo *working_dir, UserProcess* user_process,
               void* start_routine = 0, void* arg = 0, void* pthread_wrapper = 0, uint32 terminal_number = 0);
    ~UserThread() override;
    void Run() override; // not used

    UserProcess *getUserProcess() const;
    void exit(size_t* retval);
    bool setJoiner(UserThread* joiner);
    UserThread* getJoiner() { return joiner_; }

    void requestCancellation();

    CancelState getCancelState() const;
    void setCancelState(CancelState cancelState);

    CancelType getCancelType() const;
    void setCancelType(CancelType cancelType);

private:
    UserProcess* user_process_;
    UserThread* joiner_;
    CancelState cancel_state_;
    CancelType cancel_type_;
    bool cancel_queued_;
};

