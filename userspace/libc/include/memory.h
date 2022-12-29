//
// Created by nico on 06.12.22.
//
#pragma once
#include "unistd.h"
#include "stdlib.h"
#include "pthread.h"


typedef struct node_{
  struct node_ *prev;
  struct node_ *next;
  int is_free;
  void* addr;
  size_t size;
}node;

static node* start = NULL;
static node* end = NULL;
static pthread_spinlock_t mem_lock = { .lock_status = 0, .pshared = 0, .init = 1 };;

node* isAlreadyAvailable(size_t size);
int splitFreeMemory(node* available, size_t size);
int initStart(size_t size);
int createNewEntry(size_t size);
int isCorrupted();
void mergeFreeMemory();