#include "ProcessRegistry.h"
#include "UserProcess.h"
#include "kprintf.h"
#include "Console.h"
#include "Loader.h"
#include "VfsSyscall.h"
#include "File.h"
#include "ArchMemory.h"
#include "PageManager.h"
#include "ArchThreads.h"
#include "offsets.h"
#include "UserThread.h"

size_t UserProcess::thread_count = 0;

UserProcess* UserProcess::createUserProcess(ustl::string filename, FileSystemInfo* fs_info)
{
    UserProcess *user_process = new UserProcess(filename, fs_info);

    if (user_process->fd_ >= 0)
        user_process->loader_ = new Loader(user_process->fd_);

    if (!user_process->loader_ || !user_process->loader_->loadExecutableAndInitProcess())
    {
        debug(USERPROCESS, "Error: loading %s failed. Deleting process.\n", filename.c_str());
        delete user_process;
        return nullptr;
    }

    user_process->temp_first_thread_ = new UserThread("first thread", user_process->fs_info_, user_process);

    ProcessRegistry::instance()->processStart(); //should also be called if you fork a process
    return user_process;
}
UserProcess::UserProcess(ustl::string filename, FileSystemInfo* fs_info) :
    fd_(VfsSyscall::open(filename, O_RDONLY)), fs_info_(fs_info), filename_(filename) {}

UserProcess::~UserProcess()
{
  assert(Scheduler::instance()->isCurrentlyCleaningUp());
  debug(USERPROCESS, "UserProcess::~UserProcess: %s", filename_.c_str());

  delete loader_;
  loader_ = nullptr;

  if (fd_ > 0)
    VfsSyscall::close(fd_);

  delete fs_info_;
    fs_info_ = nullptr;

  ProcessRegistry::instance()->processExit();
}



