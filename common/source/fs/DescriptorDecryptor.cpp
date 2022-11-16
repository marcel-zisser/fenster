#include "DescriptorDecryptor.h"
#include "UserThread.h"
#include "UserProcess.h"
#include "ArchThreads.h"
#include "VfsSyscall.h"
#include "FileDescriptor.h"
#include "ProcessRegistry.h"

DescriptorDecryptor::DescriptorDecryptor(int32 global_fd, size_t local_fd) :
        global_fd_(global_fd),
        local_fd_(local_fd),
        reference_count_(0),
        has_no_references_(&((UserThread*)currentThread)->getUserProcess()->getLocalFdListLock(), "DescriptorDecryptor::has_no_references_") {}

DescriptorDecryptor::DescriptorDecryptor(DescriptorDecryptor& parent_mapping, UserProcess* child_process) :
  global_fd_(-1),
  local_fd_(parent_mapping.local_fd_),
  reference_count_(0),
  has_no_references_(&child_process->getLocalFdListLock(), "DescriptorDecryptor::has_no_references_") {

  assert(currentThread->loader_ && "Only user threads should be able to reference GlobalFs");
  assert(((UserThread*)currentThread)->getUserProcess()->getLocalFdListLock().isHeldBy(currentThread) && "The map of the process must be locked while openeng a reference");

  size_t local_fd = parent_mapping.local_fd_;
  int32 global_fd = parent_mapping.global_fd_;

  if (FileDescriptor::isReservedFd(local_fd))
  {
    global_fd_ = global_fd;
  }
  else if (global_fd == fd_pipes)
  {
    global_fd_ =  fd_pipes;

    ProcessRegistry::instance()->getPipeListLock().acquire();
    ProcessRegistry::instance()->getPipeFromList(local_fd)->changeNumberOfFs(1, local_fd);
    ProcessRegistry::instance()->getPipeListLock().release();
  }
  else
  {
    global_fd_ = VfsSyscall::copy(global_fd);
  }
}

DescriptorDecryptor::~DescriptorDecryptor() {
  if (FileDescriptor::isReservedFd(local_fd_))
  {
    // do nothing
  }
  else if (global_fd_ == fd_pipes)
  {
    ProcessRegistry::instance()->closePipeFileDescriptor(local_fd_);
  }
  else
  {
    VfsSyscall::close(global_fd_);
  }
}

size_t DescriptorDecryptor::openReference() {
  assert(currentThread->loader_ && "Only user threads should be able to reference GlobalFs");
  assert(((UserThread*)currentThread)->getUserProcess()->getLocalFdListLock().isHeldBy(currentThread) && "The map of the process must be locked while openeng a reference");
  return ++reference_count_;
}

size_t DescriptorDecryptor::closeReference() {
  assert(currentThread->loader_ && "Only user threads should be able to reference GlobalFs");
  assert(((UserThread*)currentThread)->getUserProcess()->getLocalFdListLock().isHeldBy(currentThread) && "The map of the process must be locked while closing a reference");
  assert(reference_count_ > 0 && "You are closing more references than exist");
  --reference_count_;

  if (!reference_count_)
    has_no_references_.signal();

  return reference_count_;
}

size_t DescriptorDecryptor::getReferenceCount() const {
  assert(currentThread->loader_ && "Only user threads should be able to access GlobalFs");
  assert(((UserThread*)currentThread)->getUserProcess()->getLocalFdListLock().isHeldBy(currentThread) && "The map of the process must be locked while accessing the reference count");

  return reference_count_;
}

int32 DescriptorDecryptor::getGlobalFd() const {
  return global_fd_;
}

size_t DescriptorDecryptor::getLocalFd() const {
  return local_fd_;
}

void DescriptorDecryptor::waitOnNoReferences() {
  assert(currentThread->loader_ && "Only user threads should be able to access GlobalFs");
  assert(((UserThread*)currentThread)->getUserProcess()->getLocalFdListLock().isHeldBy(currentThread) && "The map of the process must be locked when waiting on the condition");

  has_no_references_.wait();
}