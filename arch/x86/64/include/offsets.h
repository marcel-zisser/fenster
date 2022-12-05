#pragma once

#include "types.h"
#include "paging-definitions.h"

/**
 * These are the basic offsets for our memory layout
 */

/**
 * this is the difference between link and load base
 */
#define PHYSICAL_TO_VIRTUAL_OFFSET 0xFFFFFFFF80000000ULL

/**
 * returns the physical address of a virtual address by using the offset
 */
#define VIRTUAL_TO_PHYSICAL_BOOT(x) ((void*)(~PHYSICAL_TO_VIRTUAL_OFFSET & ((uint64)x)))

/**
 * Use only the lower canonical half for userspace
 */
#define USER_BREAK 0x0000800000000000ULL

/**
 * End of the non-canonical space, start of kernel space
 */
#define KERNEL_START 0xffff800000000000ULL

/**
 * 1/4 of virtual-address-space for stack
 */
#define USER_STACK_END 0x0000600000000000

/**
 * lowest page for user stack
 */
#define LAST_STACK_PAGE USER_BREAK/PAGE_SIZE * 3/4