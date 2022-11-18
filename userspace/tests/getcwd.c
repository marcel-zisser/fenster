#include "unistd.h"
#include "stdio.h"

// Taken from https://iq.opengenus.org/chdir-fchdir-getcwd-in-c/

int main() {

  char cwd[256];

  if (getcwd(cwd, sizeof(cwd)) != NULL)
    printf("Current working dir: %s\n", cwd);

  else {
    printf("getcwd() error");
    return 1;
  }
  return 0;
}