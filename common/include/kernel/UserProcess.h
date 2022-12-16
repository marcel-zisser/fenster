#pragma once

#include "umap.h"
#include "Mutex.h"
#include "UserThread.h"
#include "syscall-definitions.h"
#include "ulist.h"
#include "TimeLord.h"
#include "Pipe.h"
#include "SharedMemoryObject.h"
#include "RandomGenerator.h"

class UserThread;
class DescriptorDecryptor;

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

    // Always returns a valid user process or a null pointer on failure
    static UserProcess* createUserProcess(size_t pid, ustl::string filename, FileSystemInfo* fs_info);
    static UserProcess* copyUserProcess(UserProcess* parent_process);
    UserThread* createUserThread(void* start_routine, void* arg, void* pthread_wrapper, thread_creation_attr attr);
    UserThread* copyUserThread(UserThread* parent_thread);

  // Getters
    size_t getPid() const;
    const ustl::string &getFilename() const;
    int32 getFd() const;
    FileSystemInfo *getFsInfo() const;
    TimeLord* getTimeLord();

  uint64 getRandomVPN(size_t num_stack_pages, size_t num_guard_pages);
    uint64 getSpecificVPN(size_t num_stack_pages, size_t num_guard_pages, void* stack_addr);

    Mutex &getThreadMapLock();
    ustl::map<size_t, UserThread*> &getThreadMap();
    void deleteFromThreadMap(size_t tid);
    UserThread* getUserThread(size_t thread_id);

    Mutex &getDeadThreadMapLock();
    ustl::map<size_t, size_t> &getDeadThreadMap();
    void deleteDeadThreadFromMap(size_t tid);
    bool isInDeadThreadMap(const size_t thread_id);

    Mutex &getLocalFdMapLock();
    DescriptorDecryptor* deleteFromLocalFdMap(size_t local_fd);
    DescriptorDecryptor* insertIntoLocalFdMap(int32 global_fd);
    DescriptorDecryptor* insertIntoLocalFdMap(SharedMemoryObject *shm_object);
    DescriptorDecryptor* insertIntoLocalFdMap(int32 global_fd, size_t local_fd);
    DescriptorDecryptor* getDescriptorDecryptor(size_t local_fd);
    size_t getNextLowestUnusedFd();
    ustl::map<size_t, DescriptorDecryptor*> &getLocalFdMap();
    size_t unlinkShmObj(SharedMemoryObject* shm_obj);

    Mutex &getSharedVpnsLock();


    // Setters
    void setFd(int32 fd);
    void setLoader(Loader *loader);
    void setFilename(const ustl::string &filename);

    size_t decreaseActiveThreads();
    size_t increaseActiveThreads();
    size_t getActiveThreadCount();

    size_t incrementThreadIDCount();
    size_t generateNextTid();

    bool isReservedVPN(size_t vpn) const;
    bool isGuadVPN(size_t vpn) const;

    bool isExiting();
    void setExiting(size_t exiting = 1);
    void processExit(size_t exit_code);

    size_t is_execing = 0;

    ustl::list<Condition*>& getWaitCondList();
    void wakeUpWaitingThreadsOnProcessExit();
    ustl::list<UserProcess*> getProcessesToWaitOn();

    typedef struct{
      size_t readable   : 1;
      size_t writeable  : 1;
      size_t executable : 1;
      size_t shared     : 1;
    } shared_vpn;

    ustl::map<size_t, shared_vpn> &getSharedVpns();
    void insertSharedVpn(size_t vpn, shared_vpn prot);
    bool isSharedVPN(size_t vpn) const;

private:

    size_t pid_;

    int32 fd_;
    int32 exec_fd_ = -1;

    bool is_initialized_;
    size_t is_exiting_;

    Loader* loader_;
    FileSystemInfo* fs_info_;
    ustl::string filename_;

    Mutex local_fd_map_lock_;
    ustl::map<size_t, DescriptorDecryptor*> local_fd_map_;
    ustl::atomic<size_t> local_fd_counter_ = 4;

    ustl::map<size_t, UserThread*> thread_map_;
    ustl::map<size_t, size_t> dead_thread_map_;
    ustl::atomic<size_t> thread_id_counter_ = 1;
    size_t active_threads_ = 0;

    Mutex thread_map_lock_;
    Mutex dead_thread_map_lock_;
    Mutex shared_vpns_lock_;

    UserProcess(size_t pid, ustl::string minixfs_filename, FileSystemInfo* fs_info);
    UserProcess(UserProcess &child_process);

    // from the info struct
    ustl::list<Condition*> waiting_cond_list_;

    TimeLord time_;

    ustl::map<size_t, shared_vpn> shared_vpns_;
};



