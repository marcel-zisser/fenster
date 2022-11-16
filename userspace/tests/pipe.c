//
// Created by marcel on 11.11.22.
//

#include "unistd.h"
#include "stdio.h"
#include "assert.h"
#include "string.h"
#include "wait.h"

int main()
{

//  int pipefd[2];
//  pid_t cpid;
//  char buf;
//
//  if (pipe(pipefd) == -1) {
//    printf("Pipe failed!\n");
//    exit(EXIT_FAILURE);
//  }
//  printf("initial fds: %d %d\n", pipefd[0], pipefd[1]);
//
//  write(pipefd[1], "Hello World", 12);
//  char buffer[12];
//  read(pipefd[0], buffer, 12);
//
//  printf("message from pipe: %s", buffer);

  int pipefd[2];
  pid_t cpid;
  char buf;

  if (pipe(pipefd) == -1) {
    printf("Pipe failed!\n");
    exit(EXIT_FAILURE);
  }
  printf("initial fds: %d %d\n", pipefd[0], pipefd[1]);

  cpid = fork();
  if (cpid == -1) {
    exit(EXIT_FAILURE);
  }

  if (cpid == 0) {    /* Child reads from pipe */
    printf("child fds: %d %d\n", pipefd[0], pipefd[1]);
    close(pipefd[1]);          /* Close unused write end */

    while (read(pipefd[0], &buf, 1) > 0)
      write(STDOUT_FILENO, &buf, 1);

    write(STDOUT_FILENO, "\n", 1);
    close(pipefd[0]);
    exit(EXIT_SUCCESS);

  } else {            /* Parent writes argv[1] to pipe */
    printf("parent fds: %d %d\n", pipefd[0], pipefd[1]);
    sleep(3);
    char* str1 = "TEST";
    char* str2 = "BLABLABLA";
    close(pipefd[0]);          /* Close unused read end */
    write(pipefd[1], str1, strlen(str1));
    write(pipefd[1], str2, strlen(str2));
    close(pipefd[1]);          /* Reader will see EOF */
    waitpid(cpid, NULL, NULL);                /* Wait for child */
    exit(EXIT_SUCCESS);
  }
}