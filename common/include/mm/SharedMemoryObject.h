#pragma once

#include "ArchMemory.h"
#include "ustl/ulist.h"
#include "ustl/ustring.h"

class SharedMemoryObject{
  public:
  SharedMemoryObject(const char* path);
  SharedMemoryObject(size_t pid);
  ~SharedMemoryObject();

  // TODO TUTOR [SHM] ????
  ArchMemory arch_memory_;
  // TODO TUTOR [SHM] ????
  Mutex &getArchMemoryLock();

  void increaseReferenceCount();
  size_t getReferenceCount();
  void decreaseReferenceCount();

  private:
  ustl::string path_;
  size_t pid_;
  Mutex arch_memory_lock_;

  size_t references_;
};