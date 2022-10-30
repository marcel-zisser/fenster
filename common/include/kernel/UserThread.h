#pragma once

#include "Thread.h"
#include "Mutex.h"
#include "Condition.h"
#include "syscall-definitions.h"

class UserProcess;

enum class __attribute__ ((__packed__)) CancelState {CANCEL_DISABLE = 0, CANCEL_ENABLE = 1};
enum class __attribute__ ((__packed__))CancelType {CANCEL_ASYNCHRONOUS = 0, CANCEL_DEFERRED = 1};

class UserThread : public Thread {

public:
    typedef struct Info {
        UserThread* thread_;
        UserThread* joiner_;

        size_t joiner_count;
        size_t retval_;
        bool is_retval_ready_;
        Mutex retval_lock_;
        Condition retval_ready_;

        Info(UserThread* thread);
    } Info;

    UserThread(UserProcess* user_process, void* start_routine = 0, void* arg = 0, void* pthread_wrapper = 0, thread_creation_attr* attr = 0, uint32 terminal_number = 0);
    UserThread(UserThread &user_thread, UserProcess* user_process);
    ~UserThread() override;
    void preDestructor();
    void Run() override; // not used

    UserProcess *getUserProcess() const;
    void* getUserStackStartPointer() const;
    void exit(size_t retval);

    size_t getVirtualPage() const;
    void createUserRegistersAndStack();
    void copyUserRegistersAndStack(UserThread* parent_thread);
    void initializeStartRoutineRegisters(void* start_routine, void* arg, void* pthread_wrapper);


    void requestCancellation();

    bool isCancelQueued() const;

    CancelState getCancelState() const;
    void setCancelState(CancelState cancelState);
    Mutex &getCancelStateLock();

    CancelType getCancelType() const;
    void setCancelType(CancelType cancelType);
    Mutex &getCancelTypeLock();

    bool isDetached() const;
    void setDetached(bool detached);
    Mutex &getDetachedLock();

    void applyCreationAttributes(thread_creation_attr* attr);

private:
    UserProcess* user_process_;

    size_t stack_virtual_page_;

    bool cancel_queued_;

    CancelState cancel_state_;
    Mutex cancel_state_lock_;

    CancelType cancel_type_;
    Mutex cancel_type_lock_;

    bool detached_;
    Mutex detached_lock_;
};

