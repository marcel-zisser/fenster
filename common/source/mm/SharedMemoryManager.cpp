#include "SharedMemoryManager.h"
#include "Scheduler.h"
#include "assert.h"

SharedMemoryManager* SharedMemoryManager::instance_ = 0;

SharedMemoryManager *SharedMemoryManager::instance(){
  if (unlikely(!instance_))
    instance_ = new SharedMemoryManager();
  return instance_;
}

SharedMemoryManager::SharedMemoryManager() : shm_map_lock_("shared_memory_manager::shm_map_lock_"),
                                             shm_map_anonymous_lock_("shared_memory_manager::shm_map_anonymous_lock__"){}

ustl::map<ustl::string, SharedMemoryObject*> &SharedMemoryManager::getShmMap(){
  assert(shm_map_lock_.isHeldBy(currentThread) && "SHM Map should be locked by calling retrieving the map");
  return shm_map_;
}

void SharedMemoryManager::insertShmObject(ustl::string path, SharedMemoryObject *sm_object){
  assert(shm_map_lock_.isHeldBy(currentThread) && "SHM Map should be locked by calling inserting an object");
  shm_map_.push_back({path, sm_object});
}

void SharedMemoryManager::insertShmObject(size_t id, SharedMemoryObject *sm_object){
  assert(shm_map_anonymous_lock_.isHeldBy(currentThread) && "SHM Map should be locked by calling inserting an object");
  shm_anonymous_map_.push_back({id, sm_object});
}

bool SharedMemoryManager::exists(ustl::string path){
  assert(shm_map_lock_.isHeldBy(currentThread) && "SHM Map should be locked by calling when calling this function");
  return shm_map_.count(path);
}

bool SharedMemoryManager::exists(size_t id){
  assert(shm_map_anonymous_lock_.isHeldBy(currentThread) && "SHM Map should be locked by calling when calling this function");
  return shm_anonymous_map_.count(id);
}

Mutex &SharedMemoryManager::getShmMapLock(){
  return shm_map_lock_;
}


