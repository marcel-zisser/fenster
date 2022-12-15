#include "mman.h"
#include "stdio.h"
#include "tests/test-suite.h"
#include "fcntl.h"

int main(){
  int x = 0;
  int ok = shm_open("/sess", O_CREAT | O_RDWR, 0);
  ASSERT_TRUE(ok != -1, "shm_open wasnt possible");
  printf("%d\n", x++);
  ok = shm_unlink("/sess");
  ASSERT_TRUE(ok == 0, "shm_unlink returned an error");
  printf("%d\n", x++);
  // ok = shm_open("/sess", O_CREAT | O_RDWR, 0); // this should be possible
  // ASSERT_TRUE(ok != -1, "shm_open wasnt possible");
  // printf("%d\n", x++);
  // ok = shm_unlink("/sess");
  // ASSERT_TRUE(ok == 0, "shm_unlink returned an error");
  // printf("%d\n", x++);
  // ok = shm_open("/sess", O_RDWR, 0); // this should NOT be possible
  // ASSERT_TRUE(ok == -1, "shm_unlink returned an error");
  // printf("%d\n", x++);
}