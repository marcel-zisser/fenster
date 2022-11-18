//
// Created by marcel on 11.11.22.
//

#include "unistd.h"
#include "stdio.h"
#include "assert.h"
#include "string.h"
#include "wait.h"
#include "tests/test-suite.h"
#include "string.h"

#define SIMPLE_PIPE_TEST "Simple pipe Test"
#define PIPE_OVERFLOW "Pipe overflow Test"

#define ERROR_READ 3
#define ERROR_WRITE 4

#define PROCESS_COUNT 5

void simple_pipe_test();
void overflow_max_pipe_size();

int main() {
  // Only call one by one. Otherwise, multiple processes return to main and things will get messy.
  simple_pipe_test();
  overflow_max_pipe_size();
  return 0;
}

void simple_pipe_test() {
  DEBUG(SIMPLE_PIPE_TEST, "Starting testcase.")

  int pipefd[2];
  pid_t cpid;
  char buf;

  if (pipe(pipefd) == -1) {
    ASSERT_UNREACHABLE("Pipe creation should not fail.")
  }

  cpid = fork();
  if (cpid == -1) {
    ASSERT_UNREACHABLE("Fork should not fail.")
  }

  if (cpid == 0) {    /* Child reads from pipe */
    char string_buffer[5000];
    close(pipefd[1]);          /* Close unused write end */

    for (int i = 0; read(pipefd[0], &buf, 1) > 0; i++)
      string_buffer[i] = buf;

    write(STDOUT_FILENO, "Finished reading\n", 17);
    close(pipefd[0]);
    ASSERT_TRUE(strcmp(string_buffer, "String 1String2"), "Read string differs from written string.")
    exit(0);

  } else {            /* Parent writes argv[1] to pipe */
    sleep(3);
    char *str1 = "String 1";
    char *str2 = "String 2";
    close(pipefd[0]);          /* Close unused read end */
    int written = write(pipefd[1], str1, strlen(str1));
    written += write(pipefd[1], str2, strlen(str2));
    close(pipefd[1]);          /* Reader will see EOF */
    ASSERT_TRUE(written == 16, "Wrong amount of characters written")
    waitpid(cpid, NULL, NULL);                /* Wait for child */
    return;
  }
}


void overflow_max_pipe_size()
{
  DEBUG(PIPE_OVERFLOW, "Starting testcase.")

  int pipefd[2];
  pid_t cpid;
  char buf;

  if (pipe(pipefd) == -1) {
    ASSERT_UNREACHABLE("Pipe creation should not fail.")
  }

  cpid = fork();
  if (cpid == -1) {
    ASSERT_UNREACHABLE("Fork should not fail.")
  }

  if (cpid == 0) {    /* Child reads from pipe */
    close(pipefd[1]);          /* Close unused write end */

    for (int i = 0; read(pipefd[0], &buf, 1) > 0; i++);

    write(STDOUT_FILENO, "Finished reading\n", 17);
    close(pipefd[0]);
    exit(0);

  } else {            /* Parent writes argv[1] to pipe */
    char buffer[5000];

    for(int i = 0; i < 5000; i++)
    {
      buffer[i] = 'a';
    }

    close(pipefd[0]);          /* Close unused read end */
    int writtenCount = write(pipefd[1], buffer, 5000);
    close(pipefd[1]);          /* Reader will see EOF */
    ASSERT_TRUE(writtenCount == 4096, "Didn't write expected amount of characters.")
    waitpid(cpid, NULL, NULL);                /* Wait for child */
    return;
  }}