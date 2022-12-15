#pragma once

#include "ArchMemory.h"
#include "ustl/ulist.h"
#include "ustl/ustring.h"

class SharedMemoryObject{
  public:
  SharedMemoryObject(const char* path);
  ArchMemory arch_memory_;

  Mutex &getArchMemoryLock();

  void increaseReferenceCount();
  size_t getReferenceCount();
  void decreaseReferenceCount();

  private:
  ustl::string path_;
  Mutex arch_memory_lock_;

  size_t references_;
};