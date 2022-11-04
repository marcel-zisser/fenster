#pragma once

#include "Thread.h"
#include "Mutex.h"
#include "Condition.h"
#include "umap.h"
#include "UserProcess.h"

class UserThread;

class ProcessRegistry : public Thread
{
  public:

    /**
     * Constructor
     * @param root_fs_info the FileSystemInfo
     * @param progs a string-array of the userprograms which should be executed
     */
    ProcessRegistry ( FileSystemInfo *root_fs_info, char const *progs[] );
    ~ProcessRegistry();

    /**
     * Mounts the Minix-Partition with user-programs and creates processes
     */
    virtual void Run();

    /**
     * Tells us that a userprocess is being destroyed
     */
    void processExit();

    /**
     * Tells us that a userprocess is being created due to a fork or something similar
     */
    void processStart();

    /**
     * Tells us how many processes are running
     */
    size_t processCount();

    static ProcessRegistry* instance();
    void createProcess(const char* path);
    size_t forkProcess(UserProcess* parent_process);
    size_t waitProcess(UserThread* wait_calling_thread, size_t pid, int *status, size_t options);
    size_t generateNextPid();
    UserProcess::Info* getProcessInfoFromMap(size_t pid);
    ustl::map<size_t, int> &getDeadProcessMap();
    Mutex &getProcessMapLock();
    Mutex &getDeadProcessMapLock();

    bool isInDeadProcessMap(size_t pid);
    int getProcessRetVal(size_t pid);

    void removeFromProcessMap(size_t pid);

  private:

    char const **progs_;
    uint32 progs_running_;
    Mutex counter_lock_;
    Condition all_processes_killed_;
    ustl::map<size_t, UserProcess::Info*> process_map_;
    ustl::map<size_t, int> dead_process_map_;
    Mutex process_map_lock_;
    Mutex dead_process_map_lock_;
    static ProcessRegistry* instance_;
};

