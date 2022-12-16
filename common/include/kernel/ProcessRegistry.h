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
    size_t waitProcess(size_t pid, int *status, size_t options);
    size_t generateNextPid();
    ustl::map<size_t, int> &getDeadProcessMap();

    Mutex &getProcessMapLock();
    Mutex &getDeadProcessMapLock();
    Mutex &getPipeListLock();

    bool isInDeadProcessMap(size_t pid);
    bool isInProcessMap(size_t pid);
    UserProcess* getProcessFromProcessMap(size_t pid);
    ustl::map<size_t, UserProcess *> &getProcessMap();

    int getProcessRetVal(size_t pid);

    void deleteFromProcessMap(size_t pid);

    Pipe* createPipe(size_t local_fd_read, size_t local_fd_write);
    Pipe* getPipeFromList(size_t local_fd);
    size_t closePipeFileDescriptor(size_t local_fd);
    size_t writeToPipe(size_t local_fd, char *buffer, size_t count);
    size_t readFromPipe(size_t local_fd, char *buffer, size_t count);

  private:

    ustl::atomic<size_t> pid_counter = 1;
    char const **progs_;
    uint32 progs_running_;

    ustl::map<size_t, UserProcess*> process_map_;
    ustl::map<size_t, int> dead_process_map_;
    ustl::list<Pipe*> pipe_list_;

    Mutex process_map_lock_;
    Mutex dead_process_map_lock_;
    Mutex pipe_list_lock_;
    Mutex counter_lock_;
    Condition all_processes_killed_;

    static ProcessRegistry* instance_;
};

