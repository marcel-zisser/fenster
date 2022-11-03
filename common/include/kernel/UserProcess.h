#pragma once

#include "umap.h"
#include "Mutex.h"
#include "UserThread.h"
#include "syscall-definitions.h"
#include "ulist.h"

class UserThread;

class UserProcess
{
  public:

    typedef struct Info {
        UserProcess* process_;
        UserProcess* process_requesting_wait;

        size_t waiting_processes_count_;
        bool is_retval_ready;
        int retval_;
        Condition retval_ready_;

        Info(UserProcess* process);
    } Info;

    /**
     * Constructor
     * @param minixfs_filename filename of the file in minixfs to execute
     * @param fs_info filesysteminfo-object to be used
     * @param terminal_number the terminal to run in (default 0)
     *
     */
    ~UserProcess();

    Loader* getLoader() { return loader_; };

    UserThread *getFirstUserThread();

    // Always returns a valid user process or a null pointer on a failure
    static UserProcess* createUserProcess(size_t pid, ustl::string filename, FileSystemInfo* fs_info);
    static UserProcess* copyUserProcess(UserProcess* parent_process);
    UserThread* createUserThread(void* start_routine, void* arg, void* pthread_wrapper, thread_creation_attr* attr = nullptr);
    UserThread* copyUserThread(UserThread* parent_thread);


  // Getters
    size_t getPid() const;
    const ustl::string &getFilename() const;
    int32 getFd() const;
    int32 getExecFd() const;
    FileSystemInfo *getFsInfo() const;
    size_t getThreadIDCount();
    ustl::map<size_t, UserThread::Info*> &getThreadMap();
    ustl::map<size_t, size_t> &getDeadThreadMap();
    UserThread::Info* getUserThreadInfo(const size_t thread_id);
    UserThread* getUserThread(const size_t thread_id);
    void* getUserReturn(const size_t thread_id);
    uint64 getRandomVPN(size_t num_stack_pages, size_t num_guard_pages);
    uint64 getSpecificVPN(size_t num_stack_pages, size_t num_guard_pages, void* stack_addr);

    Mutex &getThreadMapLock();
    Mutex &getDeadThreadMapLock();
    Mutex &getIsExitingLock();

    bool isExiting() const;

    Mutex &getVirtualPageLock();
    size_t getActiveThreadCount();

    // Setters
    void setFd(int32 fd);
    void setExecFd(int32 execFd);
    void setLoader(Loader *loader);
    void setFilename(const ustl::string &filename);
    void setIsExiting(bool isExiting);

    size_t decreaseActiveThreads();
    size_t increaseActiveThreads();
    size_t incrementThreadIDCount();
    void deleteFromMap(size_t tid);
    void deleteDeadThreadFromMap(size_t tid);

    void clearThreads();

    size_t generateNextTid();
    bool isInDeadThreadMap(const size_t thread_id);

    bool isReservedVPN(size_t vpn) const;
    bool isGuadVPN(size_t vpn) const;

    void setFinished();
    bool isFinished();

private:
    size_t pid_;
    int32 fd_;
    int32 exec_fd_ = -1;
    Loader* loader_;
    FileSystemInfo* fs_info_;
    ustl::string filename_;
    bool is_initialized_;
    bool is_exiting_;

    size_t is_finished_;

    ustl::map<size_t, UserThread::Info*> thread_map_;
    ustl::map<size_t, size_t> dead_thread_map_;
    size_t thread_id_counter_ = 0;
    size_t active_threads_ = 0;

    Mutex thread_map_lock_;
    Mutex dead_thread_map_lock_;
    Mutex is_exiting_lock;

    UserProcess(size_t pid, ustl::string minixfs_filename, FileSystemInfo* fs_info);
    UserProcess(UserProcess &child_process);
};



