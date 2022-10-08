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

UserProcess::UserProcess(ustl::string filename, FileSystemInfo* fs_info) :
    fd_(VfsSyscall::open(filename, O_RDONLY))
{
  ProcessRegistry::instance()->processStart(); //should also be called if you fork a process

  if (fd_ >= 0)
    loader_ = new Loader(fd_);

  if (!loader_ || !loader_->loadExecutableAndInitProcess())
  {
    debug(USERPROCESS, "Error: loading %s failed!\n", filename.c_str());
    //kill();
    return;
  }

  fs_info_ = fs_info;
  temp_first_thread_ = new UserThread("first thread", fs_info_, this);
}

UserProcess::~UserProcess()
{
  assert(Scheduler::instance()->isCurrentlyCleaningUp());
  delete loader_;
  loader_ = nullptr;

  if (fd_ > 0)
    VfsSyscall::close(fd_);

  delete fs_info_;
    fs_info_ = nullptr;

  ProcessRegistry::instance()->processExit();
}



