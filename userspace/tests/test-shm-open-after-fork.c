#include "stdio.h"
#include "mman.h"
#include "fcntl.h"
#include "tests/test-suite.h"

int main(){
    char* path = "/abcd";
    int pid = fork();
    if(!pid){
        sleep(1);
        int fd = shm_open(path, O_RDWR, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");
        if(fd){
            printf("Shm_obj '%s' found, good job :)\n", path);
        }
    } else {
        int fd = shm_open(path, O_RDWR | O_CREAT, 0);
        ASSERT_TRUE(fd != -1, "shm_open failed");
        if(fd){
            printf("Shm_obj '%s' created\n", path);
        }
    }
}