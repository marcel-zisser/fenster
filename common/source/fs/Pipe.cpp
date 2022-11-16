//
// Created by marcel on 10.11.22.
//

#include "Pipe.h"
#include "PageManager.h"
#include "FileDescriptor.h"
#include "debug.h"
#include "ProcessRegistry.h"
#include "ArchMemory.h"

Pipe::Pipe(size_t local_fd_read, size_t local_fd_write):
        read_pipe_fd_(local_fd_read), write_pipe_fd_(local_fd_write), number_open_read_fds(1), number_open_write_fds(1),
        content_available_(&ProcessRegistry::instance()->getPipeListLock(), "Pipe::content_available_")
{
  assert(!FileDescriptor::isReservedFd(local_fd_read) && !FileDescriptor::isReservedFd(local_fd_write));

  this->ppn_ = PageManager::instance()->allocPPN();
}

Pipe::Pipe(const Pipe& pipe):
  read_pipe_fd_(pipe.read_pipe_fd_), read_offset(pipe.read_offset), write_pipe_fd_(pipe.write_pipe_fd_), write_offset(pipe.write_offset),
  eof_(pipe.eof_), ppn_(pipe.ppn_), content_available_(&ProcessRegistry::instance()->getPipeListLock(), pipe.content_available_.getName())
{}

Pipe &Pipe::operator=(const Pipe &other) {
  if (this == &other)
    return *this;

  this->write_pipe_fd_ = other.write_pipe_fd_;
  this->read_pipe_fd_ = other.read_pipe_fd_;
  this->write_offset = other.write_offset;
  this->read_offset = other.read_offset;
  this->eof_ = other.eof_;
  this->ppn_ = other.ppn_;

  return *this;
}

bool operator==(const Pipe &lhs, const Pipe &rhs) {
  return (lhs.read_pipe_fd_ == rhs.read_pipe_fd_) && (lhs.write_pipe_fd_ == rhs.write_pipe_fd_) && (lhs.ppn_ == rhs.ppn_);
}

Pipe::~Pipe()
{
  PageManager::instance()->freePPN(getPPN());
}

size_t Pipe::getReadPipeFd() const {
  return read_pipe_fd_;
}

size_t Pipe::getWritePipeFd() const {
  return write_pipe_fd_;
}

size_t Pipe::getReadOffset() const {
  return read_offset;
}

void Pipe::setReadOffset(size_t readOffset) {
  read_offset = readOffset;
}

size_t Pipe::getWriteOffset() const {
  return write_offset;
}

void Pipe::setWriteOffset(size_t writeOffset) {
  write_offset = writeOffset;
}

size_t Pipe::getPPN() const {
  return this->ppn_;
}

size_t Pipe::getEof() const {
  return this->eof_;
}

void Pipe::setEof(size_t eof) {
  this->eof_ = eof;
}

Condition &Pipe::getContentAvailable() {
  return content_available_;
}


void Pipe::changeNumberOfFs(size_t amount, size_t local_fd) {
  assert(ProcessRegistry::instance()->getPipeListLock().isHeldBy(currentThread));

  if (write_pipe_fd_ == local_fd)
  {
    changeNumberOfWriteFs(amount);
  }
  else if (read_pipe_fd_ == local_fd)
  {
    changeNumberOfReadFs(amount);
  }
  else {
    assert(false);
  }
}

void Pipe::changeNumberOfReadFs(size_t amount)
{
  assert(ProcessRegistry::instance()->getPipeListLock().isHeldBy(currentThread));
  this->number_open_read_fds += amount;
  debug(PROCESS_REG, "New number of open read fd's for this pipe: %ld\n", this->number_open_read_fds.load());

  if (this->number_open_read_fds == 0)
  {
    read_pipe_fd_ = -1;
  }
}

void Pipe::changeNumberOfWriteFs(size_t amount)
{
  assert(ProcessRegistry::instance()->getPipeListLock().isHeldBy(currentThread));
  this->number_open_write_fds += amount;
  debug(PROCESS_REG, "New number of open write fd's for this pipe: %ld\n", this->number_open_write_fds.load());

  if (this->number_open_write_fds == 0)
  {
    write_pipe_fd_ = -1;
    setEof(getWriteOffset());
    getContentAvailable().broadcast();
  }
}

size_t Pipe::getNumberOfOpenReadFileDescriptors() const {
  assert(ProcessRegistry::instance()->getPipeListLock().isHeldBy(currentThread));
  return this->number_open_read_fds;
}

size_t Pipe::getNumberOfOpenWriteFileDescriptors() const {
  assert(ProcessRegistry::instance()->getPipeListLock().isHeldBy(currentThread));
  return this->number_open_write_fds;
}


void Pipe::removeFd(size_t fd) {
  assert(ProcessRegistry::instance()->getPipeListLock().isHeldBy(currentThread));

  if (write_pipe_fd_ == fd)
  {
    changeNumberOfWriteFs(-1);
  }
  else if (read_pipe_fd_ == fd)
  {
    changeNumberOfReadFs(-1);
  }
  else {
    assert(false && "the fd does not belong to this pipe or it has been closed\n");
  }
}

size_t Pipe::write(char* buffer, size_t count) {
  assert(ProcessRegistry::instance()->getPipeListLock().isHeldBy(currentThread));
  debug(USERPROCESS, "pipe: trying to write: %s\n", buffer);

  size_t writable_size = (PAGE_SIZE - getWriteOffset() >= count) ? count : (PAGE_SIZE - getWriteOffset());
  memcpy((void *) (ArchMemory::getIdentAddressOfPPN(getPPN()) + getWriteOffset()), buffer, writable_size);
  setWriteOffset(getWriteOffset() + writable_size);
  debug(USERPROCESS, "pipe: written: %s\n", (char*)ArchMemory::getIdentAddressOfPPN(getPPN()));
  getContentAvailable().broadcast();

  return writable_size;
}

size_t Pipe::read(char* buffer, size_t count) {
  assert(ProcessRegistry::instance()->getPipeListLock().isHeldBy(currentThread));

//  if (getEof() != 0 && getReadOffset() == getEof())
//  {
//    return 0;
//  }

  while (getReadOffset() == getWriteOffset() && write_pipe_fd_ != (size_t)-1)
  {
    getContentAvailable().wait();
  }

  size_t readable_size = (count < getWriteOffset() - getReadOffset()) ? count : (getWriteOffset() - getReadOffset());
  memcpy((void*)buffer, (void*)(ArchMemory::getIdentAddressOfPPN(getPPN()) + getReadOffset()), readable_size);
  setReadOffset(getReadOffset() + readable_size);
  debug(USERPROCESS, "pipe: read: %s\n", buffer);

  return readable_size;
}

