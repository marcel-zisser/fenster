#pragma once

#include "ArchMemory.h"
#include "ustl/ulist.h"
#include "ustl/ustring.h"
#include "Condition.h"

class SharedMemoryObject{
public:
  SharedMemoryObject(const char* path);
  SharedMemoryObject(size_t pid);
  ~SharedMemoryObject();

  Mutex &getSharedPPNsLock();

  void increaseReferenceCount();
  size_t getReferenceCount();
  void decreaseReferenceCount();
  Mutex &getReferencesLock();
  Condition &getHasNoReferencesCondition();

  void insertSharedPPN(size_t ppn);
  ustl::list<size_t> getSharedPPNs();

  void setLength(size_t length);
  size_t getLength();

private:
  ustl::string path_;
  size_t pid_;

  Mutex shared_ppns_lock_;
  ustl::list<size_t> shared_ppns_;

  Mutex references_lock_;
  Condition has_no_references_;
  size_t references_;

  size_t length_;
};