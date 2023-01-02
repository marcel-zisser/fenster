#pragma once

#include "types.h"
#include "SharedMemoryObject.h"

class MmapObject{
public:
    MmapObject(size_t addr, size_t length, SharedMemoryObject *shm_obj);

    typedef struct{
      size_t readable   : 1;
      size_t writeable  : 1;
      size_t executable : 1;
      size_t none       : 1;
      size_t shared     : 1;
    } shared_vpn;

private:
    size_t addr_;
    size_t length_;
    SharedMemoryObject *shm_obj_;
};