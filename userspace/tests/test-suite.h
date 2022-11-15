//
// Created by whiletrue on 09.11.22.
//

#ifndef SWEB_TEST_SUITE_H
#define SWEB_TEST_SUITE_H

#ifndef DEBUG_ON
#define DEBUG_ON 1
#endif

#include "assert.h"

#define DEBUG(test_name, message) { if(DEBUG_ON) printf("%s: %s\n", test_name, message); }
#define ASSERT_TRUE(condition, message_on_false) if (!(condition)) { printf("%s", message_on_false); assert(condition); }
#define ASSERT_UNREACHABLE(message_on_reachable) { printf("%s", message_on_reachable); assert(0); }
#define KERNEL_ADDRESS 0xffffffff801d07e0

#endif //SWEB_TEST_SUITE_H
