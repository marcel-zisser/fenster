#include "stdlib.h"
#include "memory.h"
#include "stdio.h"

void *malloc(size_t size)
{

  if (size == 0){
    return 0;
  }

  pthread_spin_init(&mem_lock, 0);
  pthread_spin_lock(&mem_lock);

  if (isCorrupted()){
    pthread_spin_unlock(&mem_lock);
    exit(-1);
  }

  int retInit = initStart(size);
  if (retInit != 0){
    if (retInit == -1){
      pthread_spin_unlock(&mem_lock);
      return NULL;
    }
    pthread_spin_unlock(&mem_lock);
    return start->addr;
  }

  node* available = isAlreadyAvailable(size);
  if ( available != NULL){
    if (splitFreeMemory(available, size) == 0){
      pthread_spin_unlock(&mem_lock);
      return available->addr;
    }
  }

  if (createNewEntry(size) == -1){
    pthread_spin_unlock(&mem_lock);
    return NULL;
  }

  pthread_spin_unlock(&mem_lock);
  return end->addr;
}

void free(void *ptr)
{
  pthread_spin_init(&mem_lock, 0);
  pthread_spin_lock(&mem_lock);

  if (isCorrupted()){
    pthread_spin_unlock(&mem_lock);
    exit(-1);
  }

  int isValid = 0;
  if (ptr == NULL){
    pthread_spin_unlock(&mem_lock);
    return;
  }

  node* help_end = end;
  node* help_ptr = NULL;
  while (help_end != NULL){
    if ((help_end->addr == ptr) && (help_end->is_free == 1)){
      pthread_spin_unlock(&mem_lock);
      exit(-1);
    }
    //printf("Addr %p Ptr %p\n", help_end->addr, ptr);
    if ((help_end->addr == ptr) && (help_end->is_free == 0)){
      help_end->is_free = 1;
      isValid = 1;
    }
    help_ptr = help_end->prev;
    if ((help_end->is_free == 1) && (help_end->next == NULL)){
      //Check if it has prev
      if (help_ptr != NULL){
        help_ptr->next = NULL;
        end = help_ptr;
      } else {
        start = NULL;
        end = NULL;
      }
      sbrk(-(help_end->size + sizeof(node)));
    }
    help_end = help_ptr;

  }

  if (isValid == 0){
    //printf("Valid: %d", isValid);
    pthread_spin_unlock(&mem_lock);
    exit(-1);
  }

  mergeFreeMemory();
  pthread_spin_unlock(&mem_lock);
}

int atexit(void (*function)(void))
{
  return -1;
}

void *calloc(size_t nmemb, size_t size){
  void* retval = malloc(nmemb * size);
  char* temp = (char*) retval;

  if (retval != NULL){
    size_t i = 0;
    for (i = 0; i < (nmemb * size); i++){
      temp[i] = 0;
    }
  }

  return retval;
}

void *realloc(void *ptr, size_t size)
{
  return 0;
}

node* isAlreadyAvailable(size_t size){
  node* ptr = start;
  while(ptr != NULL){
    if(ptr->is_free && (ptr->size >= size)){
      return ptr;
    }
    ptr = ptr->next;
  }
  return NULL;
}

int splitFreeMemory(node* available, size_t size){
  if (available->size == size){
    available->is_free = 0;
    return 0;
  }
  if (available->size >= size + sizeof(node)){
    size_t free_size = available->size - size;
    available->size = size;
    available->is_free = 0;
    node* ptr = available->next;
    available->next = (node*) (((char*)available->addr) + (sizeof(char) * size));
    node* free_ptr = available->next;
    free_ptr->is_free = 1;
    free_ptr->next = ptr;
    if (free_ptr->next == NULL){
      end = free_ptr;
    }
    //ptr->prev = free_ptr;
    free_ptr->prev = available;
    /*if (free_ptr->prev == available->prev){
      return 1;
    }*/
    free_ptr->addr = free_ptr + 1;
    free_ptr->size = free_size - sizeof(node);
    if (ptr != NULL){
      ptr->prev = free_ptr;
    }
    return 0;
  }
  return -1;
}

int initStart(size_t size){
  if (start == NULL){
    //if (size >= (4096 * 5)){
    if (1){
      //printf("size: %lu\n", sizeof(node));
      start = (node*)sbrk(sizeof(node) + (sizeof(char)*size));
      if (start == (void *) -1){
        return -1;
      }
      start->next = NULL;
      start->prev = NULL;
      //start->addr = start + sizeof(snp::node);
      start->addr = start + 1;
      start->size = size;
      start->is_free = 0;
      end = start;
      return 1;
    } else {
      start = (node*)sbrk(4096 * 5);
      if (start == (void *) -1){
        return -1;
      }
      start->prev = NULL;
      //start->addr = start + sizeof(snp::node);
      start->addr = start + 1;
      start->size = size;
      start->is_free = 0;
      start->next = (node*) (((char*)start->addr) + (sizeof(char) * size));
      node* ptr = start->next;
      ptr->prev = start;
      ptr->next = NULL;
      end = ptr;
      ptr->size = (4096 * 5) - (sizeof(node) * 2) - size;
      ptr->addr = ptr + 1;
      ptr->is_free = 1;
      return 1;
    }
  }
  return 0;
}

int createNewEntry(size_t size){
  end->next = (node*)sbrk(sizeof(node) + size);

  if (end->next == (void *) -1){
    return -1;
  }
  node* ptr = end;
  end = end->next;
  end->next = NULL;
  end->prev = ptr;
  end->size = size;
  end->is_free = 0;
  end->addr = end + 1;
  //end->addr += sizeof(snp::node);
  return 0;
}

int isCorrupted(){
  node* ptr = start;

  while(ptr != NULL){

    if (ptr->next == NULL && ptr != end){
      return 1;
    }

    if (ptr->prev == NULL && ptr != start){
      return 1;
    }

    if (ptr->next != NULL && ptr != ptr->next->prev){
      return 1;
    }

    if (ptr->prev != NULL && ptr != ptr->prev->next){
      return 1;
    }

    if (ptr + 1 != ptr->addr){
      return 1;
    }

    ptr = ptr->next;
  }
  return 0;
}

void mergeFreeMemory(){
  node* ptr = start;

  while(ptr != end){
    if (ptr->is_free == 1 && ptr->next->is_free == 1){
      ptr->size += ptr->next->size;
      ptr->size += sizeof(node);
      ptr->next->next->prev = ptr;
      ptr->next = ptr->next->next;
    }
    ptr = ptr->next;
  }

}

