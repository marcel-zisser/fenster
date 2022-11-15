
#ifndef SWEB_TEST_SUITE_H
#define SWEB_TEST_SUITE_H

#ifndef DEBUG_ON
#define DEBUG_ON 1
#endif

#include "assert.h"
#include "ctype.h"
#include "fcntl.h"
#include "nonstd.h"
#include "pthread.h"
#include "sched.h"
#include "semaphore.h"
#include "stdarg.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "time.h"
#include "types.h"
#include "unistd.h"
#include "wait.h"

#define DEBUG(test_name, message, ...) do { if(DEBUG_ON) printf("%s: ", test_name); printf(message, __VA_ARGS__); printf("\n"); } while(0);
#define ASSERT_TRUE(condition, message_on_false, ...) do { if (!(condition)) { printf(message_on_false, __VA_ARGS__);  printf("\n"); assert(condition); } } while(0);
#define ASSERT_UNREACHABLE(message_on_reachable, ...) do { printf(message_on_reachable, __VA_ARGS__); printf("\n"); assert(0); } while(0)

#endif //SWEB_TEST_SUITE_H