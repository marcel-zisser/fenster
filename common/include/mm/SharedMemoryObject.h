#pragma once

#include "ArchMemory.h"
#include "ustl/ulist.h"
#include "ustl/ustring.h"

class SharedMemoryObject{
  public:
  SharedMemoryObject(const char* path);
  ArchMemory arch_memory_;

  private:
  ustl::string path_;
};