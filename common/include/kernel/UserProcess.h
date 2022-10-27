#pragma once

#include "umap.h"
#include "Mutex.h"
#include "UserThread.h"
#include "syscall-definitions.h"

class UserThread;

class UserProcess
{
  public:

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
    static UserProcess* createChildProcess(UserProcess &parent_process);
    UserThread* copyUserThread(void* start_routine, void* arg, void* pthread_wrapper);
    UserThread* createNewUserThread(void* start_routine, void* arg, void* pthread_wrapper, thread_creation_attr* attr);

    // Getters
    size_t getPid() const;
    const ustl::string &getFilename() const;
    int32 getFd() const;
    FileSystemInfo *getFsInfo() const;
    size_t getThreadCounter() const;
    ustl::map<size_t, UserThread::Info*> &getThreadMap();
    ustl::map<size_t, size_t> &getDeadThreadMap();
    UserThread::Info* getUserThreadInfo(const size_t thread_id);
    UserThread* getUserThread(const size_t thread_id);
    void* getUserReturn(const size_t thread_id);
    size_t getActiveThreads();
    uint32 getRandomVPN();
    Mutex &getThreadMapLock();
    Mutex &getDeadThreadMapLock();
    Mutex &getVirtualPageLock();
    void setProcessInitializationFlag(bool flag);

    // Setters
    void setFd(int32 fd);
    void setLoader(Loader *loader);
    void setFilename(const ustl::string &filename);
    void setActiveThreads(size_t activeThreads);

    void decreaseActiveThreads();
    void increaseActiveThreads();
    void deleteFromMap(size_t tid);
    void deleteDeadThreadFromMap(size_t tid);

    size_t generateNextTid();

    bool hasFinished();
    bool isInDeadThreadMap(const size_t thread_id);

private:
    size_t pid_;
    int32 fd_;
    Loader* loader_;
    FileSystemInfo* fs_info_;
    ustl::string filename_;
    bool is_initialized_;

    ustl::map<size_t, UserThread::Info*> thread_map_;
    ustl::map<size_t, size_t> dead_thread_map_;
    size_t thread_counter_;
    size_t active_threads_ = 0;
    Mutex thread_map_lock_;
    Mutex dead_thread_map_lock_;
    Mutex thread_counter_lock_;
    Mutex active_threads_lock_;
    Mutex virtual_page_lock_;

    UserProcess(size_t pid, ustl::string minixfs_filename, FileSystemInfo* fs_info);
    UserProcess(UserProcess &child_process);
};



