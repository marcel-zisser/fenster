#pragma once

#include "Thread.h"
#include "Mutex.h"
#include "Condition.h"
#include "syscall-definitions.h"
#include "ulist.h"
#include "uatomic.h"

class UserProcess;

enum class CancelState: uint8 {CANCEL_DISABLE = 0, CANCEL_ENABLE = 1};
enum class CancelType: uint8 {CANCEL_ASYNCHRONOUS = 0, CANCEL_DEFERRED = 1};

class UserThread : public Thread {

public:

    UserThread(UserProcess *user_process, thread_creation_attr attr, void *start_routine = nullptr, void *arg = nullptr,
               void *pthread_wrapper = nullptr, uint32 terminal_number = 0);
    UserThread(UserThread &user_thread, UserProcess* user_process);
    ~UserThread() override;
    void preDestructor();
    void Run() override; // not used
    bool schedulable() override;

    UserProcess *getUserProcess() const;
    void* getUserStackPageStart() const;
    void threadExit(size_t retval);

    void usleep(size_t usec);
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

    CancelType getCancelType();
    void setCancelType(CancelType cancelType);

    bool isDetached() const;
    void setDetached(bool detached);

    void applyCreationAttributes(thread_creation_attr attr);

    ustl::list<Condition*>& getJoinerCondList();
    Condition &getRetvalCondition();
    UserThread* getThreadToJoin();
    void setThreadToJoin(UserThread* joiner);

    size_t* moveStackForLockAttributes(size_t ppn);

    size_t *getMutexSleeperPointer();
    size_t *getMutexSchedule();

    UserProcess* getProcessToWaitOn();
    void setProcessToWaitOn(UserProcess* process);
    Condition &getRetvalConditionWaitPid();

private:
    UserProcess* user_process_;

    ustl::list<size_t> virtual_pages_list_;
    ustl::pair<size_t, size_t> reserved_virtual_pages_range_;
    ustl::pair<size_t, size_t> guard_virtual_pages_range_;

    bool cancel_queued_;

    ustl::atomic<uint8> cancel_state_;

    ustl::atomic<uint8> cancel_type_;

    ustl::atomic<bool> detached_;

    size_t end_of_sleep_rdtsc_;

    // from the info struct
    UserThread* thread_to_join_;
    Condition retval_ready_;
    ustl::list<Condition*> joiner_cond_list_;

    // info for waitpid
    UserProcess* process_to_wait_on_;
    Condition retval_ready_waitpid_;

    // lock attributes
    size_t* mutex_sleeper_pointer_;
    size_t* mutex_schedule_;
};

