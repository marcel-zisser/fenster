#include "stdio.h"
#include "sys/mman.h"
#include "assert.h"
#include "wait.h"
#include "sched.h"
#include "stdlib.h"
#include "fcntl.h"
#include "unistd.h"

#define FIRST_NUM 10
#define SECOND_NUM 11
#define THIRD_NUM 12



int main(){
     int pid = fork();
    if(!pid){
        sleep(1);
        printf("child start\n");
        int fd = shm_open("/sess", O_RDWR, 0666);
        assert(fd != -1 && "shm_open failed");

        char* addr1 = (char*)mmap(0, 4096 * 1, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
        char* addr2 = (char*)mmap(0, 4096 * 1, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
        char* addr3 = (char*)mmap(0, 4096 * 1, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 4096);
        assert(addr1 != (char*)-1 && "mmap failed in child\n");
        // addr1[0] = 10;
        printf("%p\n", addr1);     
        printf("%p\n", addr2);     
        printf("%p\n", addr3);     

        ftruncate(fd, 1 * 4096);
        assert(munmap(addr1, 4096) != -1);
        assert(munmap(addr2, 4096) != -1);
        assert(munmap(addr3, 4096) != -1);
        printf("child exit\n");
        exit(0);
       
    } else {
        printf("parent start\n");
        int fd = shm_open("/sess", O_CREAT | O_RDWR, 0666);
        assert(fd != -1 && "shm_open failed");

        int ft = ftruncate(fd, 3*4096);
        assert(ft != -1 && "ftruncate failed");

        char* addr1 = (char*)mmap(0, 4096 * 3, PROT_WRITE | PROT_READ, MAP_SHARED, fd, 0);
        assert(addr1 != (char*)-1 && "mmap failed\n");
        
        for (size_t i = 0; i < 3; i++)
        {
            addr1[i * 4096] = 1;
        }
        sleep(2);
        printf("here\n");
        for (size_t i = 0; i < 3; i++)
        {
            printf("%ld %d\n", i, addr1[i * 4096]);
            // assert(addr1[i * 4096] == 1);
        }
        assert(0);
    }
}

