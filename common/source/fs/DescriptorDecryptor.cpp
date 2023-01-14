#include "DescriptorDecryptor.h"
#include "UserThread.h"
#include "UserProcess.h"
#include "ArchThreads.h"
#include "VfsSyscall.h"
#include "FileDescriptor.h"
#include "ProcessRegistry.h"

DescriptorDecryptor::DescriptorDecryptor(int32 global_fd, size_t local_fd, UserProcess* process) :
        global_fd_(global_fd),
        shm_obj_(nullptr),
        local_fd_(local_fd),
        reference_count_(0),
        has_no_references_(&process->getLocalFdMapLock(), "DescriptorDecryptor::has_no_references_") {
}

DescriptorDecryptor::DescriptorDecryptor(SharedMemoryObject* shm_obj, size_t local_fd, UserProcess* process, size_t oflag, size_t mode) :
        global_fd_(-1),
        shm_obj_(shm_obj),
        local_fd_(local_fd),
        oflag_(oflag),
        mode_(mode),
        reference_count_(0),
        has_no_references_(&process->getLocalFdMapLock(), "DescriptorDecryptor::has_no_references_") {
}

DescriptorDecryptor::DescriptorDecryptor(DescriptorDecryptor& parent_mapping, UserProcess* child_process) :
  global_fd_(-1),
  shm_obj_(parent_mapping.shm_obj_),
  local_fd_(parent_mapping.local_fd_),
  reference_count_(0),
  has_no_references_(&child_process->getLocalFdMapLock(), "DescriptorDecryptor::has_no_references_") {

  assert(currentThread->loader_ && "Only user threads should be able to reference GlobalFs");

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

  // assert(global_fd_ != -1); // assertion from nives, dont know if I really need it
}

size_t DescriptorDecryptor::closeDescriptor() {
  if (FileDescriptor::isReservedFd(local_fd_))
  {
    return 0;
  }
  else if (global_fd_ == fd_pipes)
  {
    return ProcessRegistry::instance()->closePipeFileDescriptor(local_fd_);
  }
  else if(shm_obj_ != nullptr){
    debug(SHARED_MEM, "%s\n", currentThread->getName());
    shm_obj_->getReferencesLock().acquire();
    shm_obj_->decreaseReferenceCount();
    if(shm_obj_->getReferenceCount() == 0 && shm_obj_->isUnlinked()){
      shm_obj_->getReferencesLock().release();
      delete shm_obj_;
    } else {
      shm_obj_->getReferencesLock().release();
    }
  }
  {
    return VfsSyscall::close(global_fd_);
  }
}

size_t DescriptorDecryptor::openReference() {
  assert(currentThread->loader_ && "Only user threads should be able to reference GlobalFs");
  assert(((UserThread *) currentThread)->getUserProcess()->getLocalFdMapLock().isHeldBy(currentThread) && "The map of the process must be locked while openeng a reference");
  return ++reference_count_;
}

size_t DescriptorDecryptor::closeReference() {
  assert(currentThread->loader_ && "Only user threads should be able to reference GlobalFs");
  assert(((UserThread *) currentThread)->getUserProcess()->getLocalFdMapLock().isHeldBy(currentThread) && "The map of the process must be locked while closing a reference");
  assert(reference_count_ > 0 && "You are closing more references than exist");
  --reference_count_;

  if (!reference_count_)
    has_no_references_.broadcast();

  return reference_count_;
}

size_t DescriptorDecryptor::getReferenceCount() const {
  assert(currentThread->loader_ && "Only user threads should be able to access GlobalFs");
  assert(((UserThread *) currentThread)->getUserProcess()->getLocalFdMapLock().isHeldBy(currentThread) && "The map of the process must be locked while accessing the reference count");

  return reference_count_;
}

int32 DescriptorDecryptor::getGlobalFd() const {
  return global_fd_;
}

size_t DescriptorDecryptor::getLocalFd() const {
  return local_fd_;
}

SharedMemoryObject *DescriptorDecryptor::getShmObject() const {
  return shm_obj_;
}

size_t DescriptorDecryptor::getOflag() const {
  return oflag_;
}
size_t DescriptorDecryptor::getMode() const {
  return mode_;
}

void DescriptorDecryptor::setOflag(size_t oflag){
  oflag_ = oflag;
}
void DescriptorDecryptor::setMode(size_t mode){
  mode_ = mode;
}

void DescriptorDecryptor::waitOnNoReferences() {
  assert(currentThread->loader_ && "Only user threads should be able to access GlobalFs");
  assert(((UserThread *) currentThread)->getUserProcess()->getLocalFdMapLock().isHeldBy(currentThread) && "The map of the process must be locked when waiting on the condition");

  has_no_references_.wait();
}