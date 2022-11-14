//
// Created by marcel on 10.11.22.
//

#ifndef SWEB_PIPE_H
#define SWEB_PIPE_H

#include "types.h"
#include "Mutex.h"
#include "Condition.h"
#include "uatomic.h"

class Pipe {
  public:
    Pipe(size_t local_fd_read, size_t local_fd_write);
    Pipe(const Pipe& pipe);
    Pipe& operator=(const Pipe& other);
    friend bool operator==(const Pipe& lhs, const Pipe& rhs);
    ~Pipe();

    // Getters
    size_t getReadPipeFd() const;
    size_t getWritePipeFd() const;
    size_t getReadOffset() const;
    size_t getWriteOffset() const;
    size_t getEof() const;
    size_t getPPN() const;
    size_t getNumberOfOpenFileDescriptors() const;
    Mutex &getPipeLock();
    Condition &getContentAvailable();

    // Setters
    void setReadPipeFd(size_t readPipe);
    void setWritePipeFd(size_t writePipe);
    void setReadOffset(size_t readOffset);
    void setWriteOffset(size_t writeOffset);
    void setEof(size_t eof);
    void changeNumberOfOpenFiledescriptors(size_t amount);
    void removeFd(size_t fd);

private:
    size_t read_pipe_fd_;
    size_t read_offset = 0;
    size_t write_pipe_fd_;
    size_t write_offset = 0;
    size_t eof_ = 0;

    size_t ppn_;

    ustl::atomic<size_t> number_open_fds;

    Mutex pipe_lock_;
    Condition content_available_;
};


#endif //SWEB_PIPE_H
