//
// Created by marcel on 10.11.22.
//

#include "Pipe.h"
#include "PageManager.h"
#include "FileDescriptor.h"
#include "debug.h"
#include "ProcessRegistry.h"

Pipe::Pipe(size_t local_fd_read, size_t local_fd_write):
        read_pipe_fd_(local_fd_read), write_pipe_fd_(local_fd_write), number_open_fds(2),
        pipe_lock_("Pipe::pipe_lock_"), content_available_(&ProcessRegistry::instance()->getPipeListLock(), "Pipe::content_available_")
{
  assert(!FileDescriptor::isReservedFd(local_fd_read) && !FileDescriptor::isReservedFd(local_fd_write));

  this->ppn_ = PageManager::instance()->allocPPN();
}

Pipe::Pipe(const Pipe& pipe):
  read_pipe_fd_(pipe.read_pipe_fd_), read_offset(pipe.read_offset), write_pipe_fd_(pipe.write_pipe_fd_), write_offset(pipe.write_offset),
  eof_(pipe.eof_), ppn_(pipe.ppn_), pipe_lock_(pipe.pipe_lock_.getName()), content_available_(&pipe_lock_, pipe.content_available_.getName())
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

void Pipe::setReadPipeFd(size_t readPipe) {
  read_pipe_fd_ = readPipe;
}

void Pipe::setWritePipeFd(size_t writePipe) {
  write_pipe_fd_ = writePipe;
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
 Mutex &Pipe::getPipeLock() {
  return pipe_lock_;
}

Condition &Pipe::getContentAvailable() {
  return content_available_;
}

void Pipe::changeNumberOfOpenFiledescriptors(size_t amount) {
  this->number_open_fds += amount;
  debug(PROCESS_REG, "New number of open fd's for this pipe: %ld\n", this->number_open_fds.load());
}

size_t Pipe::getNumberOfOpenFileDescriptors() const {
  return this->number_open_fds;
}

void Pipe::removeFd(size_t fd) {
  if (write_pipe_fd_ == fd)
  {
    write_pipe_fd_ = -1;
    setEof(getWriteOffset());
    changeNumberOfOpenFiledescriptors(-1);
  }
  else if (read_pipe_fd_ == fd)
  {
    read_pipe_fd_ = -1;
    changeNumberOfOpenFiledescriptors(-1);
  }

  assert(false && "the fd does not belong to this pipe or it has been closed\n");
}

