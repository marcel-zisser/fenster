#pragma once

#include "umap.h"
#include "UserThread.h"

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

    UserThread *getFirstUserThread() { return thread_map_[pid_]->first; };

    // Always returns a valid user process or a null pointer on a failure
    static UserProcess* createUserProcess(size_t pid, ustl::string filename, FileSystemInfo* fs_info);
    size_t getPid() const;
    const ustl::string &getFilename() const;
    int32 getFd() const;
    FileSystemInfo *getFsInfo() const;
    size_t getThreadCounter() const;
    size_t generateNextTid();
    UserThread* createNewUserThread(void* start_rountine);
    bool hasFinished();
    UserThread* returnUserThreadIfInMap(const size_t thread_id);

    ustl::map<size_t, ustl::pair<UserThread*, size_t>*> &getThreadMap();

private:
    size_t pid_;
    int32 fd_;
    Loader* loader_;
    FileSystemInfo* fs_info_;
    ustl::string filename_;

    ustl::map<size_t, ustl::pair<UserThread*, size_t>*> thread_map_;
    size_t thread_counter_;

    UserProcess(size_t pid, ustl::string minixfs_filename, FileSystemInfo* fs_info);
};



