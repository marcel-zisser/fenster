#include <stdio.h>
#include <sys/mman.h>
#include "assert.h"
#include "./tests/test-suite.h"
#define LEN 4097

#define ON_DEMAND_LENGTH 600 * 4096
#define ON_DEMAND_PAGES_ON_KEYSTROKE 5

void simple_mmap();
void accessPROT_NONE_Mappings();
void writeWithoutPROT_WRITE();
void mmapOnDemand();

int main(){
//    simple_mmap();
    // accessPROT_NONE_Mappings();
    // writeWithoutPROT_WRITE();
    mmapOnDemand();
}

void simple_mmap(){
    int* map = (int*)mmap(0, LEN, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    assert(map != (void*)-1);
    
    for (size_t i = 0; i < LEN / sizeof(int); i++)
    {
        map[i] = i;
    }

    int* map2 = (int*)mmap(0, LEN, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    assert(map2 != (void*)-1);
    
    for (size_t i = 0; i < LEN / sizeof(int); i++)
    {
        map2[i] = LEN - i;
    }
    
    for (size_t i = 0; i < LEN / sizeof(int); i++)
    {
        assert(map[i] == i);
        assert(map2[i] == LEN - i);
    }

    getchar();
    printf("Done\n");
}

void accessPROT_NONE_Mappings(){
    int* map = (int*)mmap(0, LEN, PROT_NONE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    map[0] = 5;
    ASSERT_UNREACHABLE("You shouldn't be able to access this memory region");
}

void writeWithoutPROT_WRITE(){
    int* map = (int*)mmap(0, LEN, PROT_WRITE | PROT_READ, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    map[0] = 5;
    printf("This should be printed\n");
    ASSERT_TRUE(map[0] == 5, "Value not correct, this should have worked!");

    int* map1 = (int*)mmap(0, LEN, PROT_READ, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);
    map1[0] = 5;
    printf("This should NOT be printed\n");
    ASSERT_UNREACHABLE("You shouldn't be allowed to write on this page!");
}

void mmapOnDemand(){
    int* map = (int*)mmap(0, ON_DEMAND_LENGTH, PROT_WRITE | PROT_READ, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    printf("only a few pages should be used!\n");
    size_t index = 0;
    size_t counter = 10;
    while(counter-- != 0){
        printf("Press a button to write on pages, page count should shrink\n");
        for(int i = 0; i < ON_DEMAND_PAGES_ON_KEYSTROKE; i++){
            map[index] = 5;
            ASSERT_TRUE(map[index] == 5, "Value is wrong");
            index += (4096) / sizeof(int);
        }
        getchar();
    }
}