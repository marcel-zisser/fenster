#include "MmapObject.h"

MmapObject::MmapObject(size_t addr, size_t length, SharedMemoryObject *shm_obj) : addr_(addr), length_(length), shm_obj_(shm_obj){}