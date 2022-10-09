#pragma once

class UserThread;

class UserProcess
{
  public:

    static size_t thread_count;
    /**
     * Constructor
     * @param minixfs_filename filename of the file in minixfs to execute
     * @param fs_info filesysteminfo-object to be used
     * @param terminal_number the terminal to run in (default 0)
     *
     */
    ~UserProcess();

    Loader* getLoader() { return loader_; };

    UserThread *getFirstUserThread() { return temp_first_thread_; };

    // Always returns a valid user process or a null pointer on a failure
    static UserProcess* createUserProcess(ustl::string filename, FileSystemInfo* fs_info);

  private:
    int32 fd_;
    Loader* loader_;
    FileSystemInfo* fs_info_;
    ustl::string filename_;

    // TODO: change to map
    UserThread *temp_first_thread_;

    UserProcess(ustl::string minixfs_filename, FileSystemInfo* fs_info);
};



