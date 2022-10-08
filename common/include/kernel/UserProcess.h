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
    UserProcess(ustl::string minixfs_filename, FileSystemInfo* fs_info);
    ~UserProcess();

    Loader* getLoader() { return loader_; };

    UserThread *getFirstUserThread() { return temp_first_thread_; };

  private:
    int32 fd_;
    Loader* loader_;
    FileSystemInfo* fs_info_;

    // TODO: change to map
    UserThread *temp_first_thread_;
};



