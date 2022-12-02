#include "stdio.h"
#include "stdlib.h"
#include "assert.h"
#include <unistd.h>

#define ERROR_CREATE_PIPE 1
#define ERROR_CREATE_PROCESS 2
#define ERROR_READ 3
#define ERROR_WRITE 4

#define PROCESS_COUNT 5

// the basic idea taken from the video: https://www.youtube.com/watch?v=VzCawLzITh0
int main(int argc, char* argv[]) {
  int pids[PROCESS_COUNT];
  int pipes[PROCESS_COUNT + 1][2];

  for (int pipe_counter = 0; pipe_counter < PROCESS_COUNT + 1; pipe_counter++) {
    if (pipe(pipes[pipe_counter]) == -1) {
      printf("Error with creating pipe\n");
      return 1;
    }
  }

  for (int process_counter = 0; process_counter < PROCESS_COUNT; process_counter++) {
    pids[process_counter] = fork();
    if (pids[process_counter] == -1) {
      printf("Error with creating process\n");
      return 2;
    }
    if (pids[process_counter] == 0) {
      // Child process
      for (int pipe_counter = 0; pipe_counter < PROCESS_COUNT + 1; pipe_counter++) {
        if (process_counter != pipe_counter) { // close reads on all pipies except the one on which the child is working
          close(pipes[pipe_counter][0]);
        }
        if (process_counter + 1 != pipe_counter) { // close writes on all pipies except the next one in which the child is going to write
          close(pipes[pipe_counter][1]);
        }
      }
      int read_value;
      if (read(pipes[process_counter][0], &read_value, sizeof(int)) == -1) {
        printf("Error at reading\n");
        return ERROR_READ;
      }

      printf("(%d) Got %d\n", process_counter, read_value);
      read_value++;

      if (write(pipes[process_counter + 1][1], &read_value, sizeof(int)) == -1) {
        printf("Error at writing\n");
        return ERROR_WRITE;
      }

      printf("(%d) Sent %d\n", process_counter, read_value);
      close(pipes[process_counter][0]);
      close(pipes[process_counter + 1][1]);
      return 0;
    }
  }

  // Main process
  for (int process_counter = 0; process_counter < PROCESS_COUNT + 1; process_counter++) {
    if (process_counter != PROCESS_COUNT) {
      close(pipes[process_counter][0]);
    }
    if (process_counter != 0) {
      close(pipes[process_counter][1]);
    }
  }

  int start_value = 10;

  printf("Main process sent %d\n", start_value);
  if (write(pipes[0][1], &start_value, sizeof(int)) == -1) {
    printf("Error at writing\n");
    return ERROR_WRITE;
  }
  if (read(pipes[PROCESS_COUNT][0], &start_value, sizeof(int)) == -1) {
    printf("Error at reading\n");
    return ERROR_READ;
  }
  printf("The final result is %d\n", start_value);
  close(pipes[0][1]);
  close(pipes[PROCESS_COUNT][0]);

  return 0;
}


