#pragma once

#include "Thread.h"
#include "Mutex.h"
#include "Condition.h"
#include "syscall-definitions.h"
#include "ulist.h"

class UserProcess;

enum class CancelState: uint8 {CANCEL_DISABLE = 0, CANCEL_ENABLE = 1};
enum class CancelType: uint8 {CANCEL_ASYNCHRONOUS = 0, CANCEL_DEFERRED = 1};

class UserThread : public Thread {

public:

    UserThread(UserProcess* user_process, void* start_routine = nullptr, void* arg = nullptr,
               void* pthread_wrapper = nullptr, thread_creation_attr* attr = nullptr, uint32 terminal_number = 0);
    UserThread(UserThread &user_thread, UserProcess* user_process);
    ~UserThread() override;
    void preDestructor();
    void Run() override; // not used
    bool schedulable() override;

    UserProcess *getUserProcess() const;
    void* getUserStackStartPointer() const;
    void threadExit(size_t retval);

    void sleep(size_t seconds);
    bool isSleeping() const;

    ustl::list<size_t> &getVirtualPagesList();
    ustl::pair<size_t, size_t> &getReservedVirtualPagesRange();
    ustl::pair<size_t, size_t> &getGuardVirtualPagesRange();

    void createUserRegistersAndStack(size_t stacksize = 20480, size_t guardsize = 4096, void* stack_addr = nullptr);
    void copyUserRegistersAndStack(UserThread* parent_thread);
    void initializeStartRoutineRegisters(void* start_routine, void* arg, void* pthread_wrapper);

    void requestCancellation();
    bool isCanceledOnSchedule();
    void setupCanceledOnSchedule();
    bool isCanceledOnSyscall();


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

    ustl::list<Condition*>& getJoinerCondList();
    Condition &getRetvalCondition();
    UserThread* getThreadToJoin();
    void setThreadToJoin(UserThread* joiner);

private:
    UserProcess* user_process_;

    ustl::list<size_t> virtual_pages_list_;
    ustl::pair<size_t, size_t> reserved_virtual_pages_range_;
    ustl::pair<size_t, size_t> guard_virtual_pages_range_;

    bool cancel_queued_;

    CancelState cancel_state_;
    Mutex cancel_state_lock_;

    CancelType cancel_type_;
    Mutex cancel_type_lock_;

    bool detached_;
    Mutex detached_lock_;

    size_t end_of_sleep_rdtsc_;

    // from the info struct
    UserThread* thread_to_join_;
    Condition retval_ready_;
    ustl::list<Condition*> joiner_cond_list_;
};

