//
// Created by whiletrue on 16.11.22.
//

#include "types.h"
#include "Condition.h"
#include "SharedMemoryObject.h"

#ifndef SWEB_LOCALFD_H
#define SWEB_LOCALFD_H

class UserProcess;
class SharedMemoryObject;

class DescriptorDecryptor {
public:
  DescriptorDecryptor(int32 global_fd, size_t local_fd, UserProcess* process);
  DescriptorDecryptor(SharedMemoryObject* shm_object, size_t local_fd, UserProcess* process, size_t oflag, size_t mode);
  DescriptorDecryptor(DescriptorDecryptor& parent_mapping,  UserProcess* child_process);

  size_t openReference();
  size_t closeReference();
  size_t closeDescriptor();

  size_t getReferenceCount() const;
  int32 getGlobalFd() const;
  size_t getLocalFd() const;
  SharedMemoryObject* getShmObject() const;

  size_t getOflag() const;
  size_t getMode() const;

  void setOflag(size_t oflag);
  void setMode(size_t mode);

  void waitOnNoReferences();

private:
  int32 global_fd_;
  SharedMemoryObject *shm_obj_ = nullptr;
  size_t local_fd_;

  size_t oflag_;
  size_t mode_;

  size_t reference_count_;
  Condition has_no_references_;
};

#endif //SWEB_LOCALFD_H
