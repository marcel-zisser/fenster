//
// Created by ema265 on 18.10.22.
//

#include <stdio.h>
#include "time.h"

int main()
{
    unsigned a, d;

    asm volatile("rdtsc" : "=a" (a), "=d" (d));
    unsigned long timestamp_1 = ((unsigned long)a) | (((unsigned long)d) << 32);
    printf("%ld\n", timestamp_1);

    sleep(5);

    asm volatile("rdtsc" : "=a" (a), "=d" (d));
    unsigned long timestamp_2 = ((unsigned long)a) | (((unsigned long)d) << 32);
    printf("%ld\n", timestamp_2);

    printf("%ld",( timestamp_2 - timestamp_1)/CLOCKS_PER_SEC);


}
