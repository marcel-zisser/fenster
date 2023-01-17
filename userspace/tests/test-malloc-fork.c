#include "stdio.h"
#include "stdlib.h"
// #include "./tests/test-suite.h"
#include "wait.h"
#include "assert.h"

int main(){
  char* first_section = malloc(100 * 4096);
  printf("start: %p\n", (void*)first_section);
  for(int i = 0; i < 100; i++){
    first_section[i * 4096] = 10;
  }

  int pid = fork();
  if(!pid){
    sleep(1);
    char* x = malloc(100 * 4096);
    printf("child: %p\n", (void*)x);

    for(int i = 0; i < 100; i++){
      assert(first_section[i * 4096] == 10);
    }

    for(int i = 0; i < 100; i++){
      x[i * 4096] = 20;
    }

    for(int i = 0; i < 100; i++){
      assert(first_section[i * 4096] == 10);
    }
    printf("child done\n");
    exit(0);
  } else {
    for(int i = 0; i < 100; i++){
      assert(first_section[i * 4096] == 10);
    }
    waitpid(pid,0,0);
    printf("parent done\n");
  }
}