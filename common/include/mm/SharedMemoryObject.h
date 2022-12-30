#pragma once

#include "ArchMemory.h"
#include "ustl/ulist.h"
#include "ustl/ustring.h"

class SharedMemoryObject{
public:
  SharedMemoryObject(const char* path);
  SharedMemoryObject(size_t pid);
  ~SharedMemoryObject();

  Mutex &getSharedPPNsLock();

  void increaseReferenceCount();
  size_t getReferenceCount();
  void decreaseReferenceCount();

  void insertSharedPPN(size_t ppn);
  ustl::list<size_t> getSharedPPNs();

  void setLength(size_t length);
  size_t getLength();

private:
  ustl::string path_;
  size_t pid_;

  Mutex shared_ppns_lock_;
  ustl::list<size_t> shared_ppns_;

  size_t references_;
  size_t length_;
};