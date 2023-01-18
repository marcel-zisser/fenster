#include "stdio.h"
#include "pthread.h"
#include "./tests/test-suite.h"

#define BASIC_CREATE "Basic thread creation Test"
#define CREATE_FUNCTION_ARGUMENTS "Passing arguments to function Test"
#define CREATE_RETVAL "Function retVal Test"
#define CREATE_WITH_NULL "NULL as thread parameter Test"
#define CREATE_WITH_KERNEL_ADDRESS "Kernel address as thread parameter Test"
#define CREATE_WITH_FUNCTION_NULL "NULL as thread parameter Test"
#define CREATE_WITH_FUNCTION_KERNEL_ADDRESS "Kernel address as thread parameter Test"
#define CREATE_WITH_INVALID_PTHREAD_ATTR "Invalid pthread_attr Test"
#define CREATE_LOTS_OF_THREADS "Creation of a lot of threads Test"
#define CREATED_THREADS_CREATING_THREADS "Created threads create even more threads Test"
#define ACCESS_STACK_OF_PARENT "Accessing a variable on the stack of the parent Test"
#define RECURSION_AND_STACK_ACCESS "Recursion and stack access Test"

void basic_create_test();
void basic_create_with_arguments_test();
void basic_create_retVal_test();
void create_with_thread_null();
void create_with_thread_kernel_address();
void create_with_thread_function_null();
void create_with_thread_function_kernel_address();
void create_with_invalid_pthread_attr();
void create_a_lot_of_threads();
void created_threads_create_even_more_threads();
void access_stack_of_parent();
void recursion_and_stack_access_test();

int global = 0;

int main() {
  // NOTE: PLEASE UNCOMMENT ONE FUNCTION AT THE TIME AND TEST FOR FUNCTIONALITY
    basic_create_test();
  //  basic_create_with_arguments_test();
  //  basic_create_retVal_test();
  //  create_with_invalid_pthread_attr();
  //  create_a_lot_of_threads();
  //  created_threads_create_even_more_threads();
  //  access_stack_of_parent();
  //  recursion_and_stack_access_test();
  //  create_with_thread_null();  //Only works stand-alone
  //  create_with_thread_kernel_address();  //Only works stand-alone
  //  create_with_thread_function_null(); //Not finished //Only works stand-alone
  //  create_with_thread_function_kernel_address(); // Not finished //Only works stand-alone
  return 0;
}

void basic_function(){
  global = 1;
}

void basic_function_with_argument(int value){
  global = value;
}

int basic_retVal_test(){
  return 5;
}

void function_to_create_more_threads(size_t num_of_threads)
{
  pthread_t threads[num_of_threads/10];
  int create_retVal = 0;
  int retVal = 0;

  for(int i = 0; i < num_of_threads/10; i++) {
    create_retVal = pthread_create(&threads[i], NULL, ((void *(*)(void *)) &basic_function), NULL);
    ASSERT_TRUE(create_retVal != -1, "Thread creation failed, although it shouldn't.")
  }

  for(int i = 0; i < num_of_threads/10; i++) {
    pthread_join(threads[i], (void *) &retVal);
    ASSERT_TRUE(retVal != -1, "Thread did not return correct value. (Implicit exit call).")
  }
}

void basic_create_test()
{
  DEBUG(BASIC_CREATE, "Starting Testcase\n")
  pthread_t thread;

  int creation_retVal = pthread_create(&thread, NULL, (void*(*)(void*))&basic_function, NULL);
  ASSERT_TRUE(creation_retVal != -1, "pthread_create returned an error number.\n")

  pthread_join(thread, NULL);
  ASSERT_TRUE(global == 1, "Thread did not set global variable correctly.")
  global = 0;
}

void basic_create_with_arguments_test()
{
  DEBUG(CREATE_FUNCTION_ARGUMENTS, "Starting Testcase\n")
  pthread_t thread;
  size_t value = 5;

  int creation_retVal = pthread_create(&thread, NULL, (void*(*)(void*))&basic_function_with_argument, (void*)value);
  ASSERT_TRUE(creation_retVal != -1, "pthread_create returned an error number.\n")

  pthread_join(thread, NULL);
  ASSERT_TRUE(global == value, "Thread did not set global variable correctly.")
  global = 0;
}

void basic_create_retVal_test()
{
  DEBUG(CREATE_RETVAL, "Starting Testcase\n")
  pthread_t thread;
  int retVal = 0;

  int creation_retVal = pthread_create(&thread, NULL, (void*(*)(void*))&basic_retVal_test, NULL);
  ASSERT_TRUE(creation_retVal != -1, "pthread_create returned an error number.\n")

  pthread_join(thread, (void*)&retVal);
  ASSERT_TRUE(retVal == 5, "Thread did not return the correct value.\n")
}

void create_with_thread_null()
{
  DEBUG(CREATE_WITH_NULL, "Starting Testcase\n")

  pthread_create(NULL, NULL, (void*(*)(void*))&basic_function, NULL);
  ASSERT_UNREACHABLE("Should never continue process if passed thread was NULL.")
}

void create_with_thread_kernel_address()
{
  DEBUG(CREATE_WITH_KERNEL_ADDRESS, "Starting Testcase\n")

  pthread_create((void*)KERNEL_ADDRESS, NULL, (void*(*)(void*))&basic_function, NULL);
  ASSERT_UNREACHABLE("Should never continue process if passed thread was NULL.")
}

void create_with_thread_function_null()
{
  DEBUG(CREATE_WITH_FUNCTION_NULL, "Starting Testcase\n")
  pthread_t thread;

  pthread_create(&thread, NULL, NULL, NULL);
  ASSERT_UNREACHABLE("Should never continue process if passed thread was NULL.")
}

void create_with_thread_function_kernel_address()
{
  DEBUG(CREATE_WITH_FUNCTION_KERNEL_ADDRESS, "Starting Testcase\n")

  pthread_create((void*)KERNEL_ADDRESS, NULL, (void*(*)(void*))KERNEL_ADDRESS, NULL);
  ASSERT_UNREACHABLE("Should never continue process if passed thread was NULL.")
}

void create_with_invalid_pthread_attr()
{
  DEBUG(CREATE_WITH_INVALID_PTHREAD_ATTR, "Starting Testcase\n")
  pthread_t thread;
  pthread_attr_t attr;
  int creation_retVal = 0;

  pthread_attr_init(&attr);
  attr.detach_state = 5;
  creation_retVal = pthread_create(&thread, &attr, (void*(*)(void*))&basic_retVal_test, NULL);
  ASSERT_TRUE(creation_retVal == -1, "Wrongfully created thread with invalid pthread_attr.\n")
  pthread_attr_destroy(&attr);

  pthread_attr_init(&attr);
  attr.inherit_scheduler = 5;
  creation_retVal = pthread_create(&thread, &attr, (void*(*)(void*))&basic_retVal_test, NULL);
  ASSERT_TRUE(creation_retVal == -1, "Wrongfully created thread with invalid pthread_attr.\n")
  pthread_attr_destroy(&attr);

  pthread_attr_init(&attr);
  attr.sched_policy = 5;
  creation_retVal = pthread_create(&thread, &attr, (void*(*)(void*))&basic_retVal_test, NULL);
  ASSERT_TRUE(creation_retVal == -1, "Wrongfully created thread with invalid pthread_attr.\n")
  pthread_attr_destroy(&attr);

  pthread_attr_init(&attr);
  attr.stacksize = 1024;
  creation_retVal = pthread_create(&thread, &attr, (void*(*)(void*))&basic_retVal_test, NULL);
  ASSERT_TRUE(creation_retVal == -1, "Wrongfully created thread with invalid pthread_attr.\n")
  pthread_attr_destroy(&attr);

  pthread_attr_init(&attr);
  attr.scope = 5;
  creation_retVal = pthread_create(&thread, &attr, (void*(*)(void*))&basic_retVal_test, NULL);
  ASSERT_TRUE(creation_retVal == -1, "Wrongfully created thread with invalid pthread_attr.\n")
  pthread_attr_destroy(&attr);
}

void create_a_lot_of_threads()
{
  DEBUG(CREATE_LOTS_OF_THREADS, "Starting Testcase\n")

  int number_of_threads = 50;
  pthread_t threads[number_of_threads];
  int create_retVal = 0;
  int retVal = 0;

  for(int i = 0; i < number_of_threads; i++) {
    create_retVal = pthread_create(&threads[i], NULL, ((void *(*)(void *)) &basic_function), NULL);
    ASSERT_TRUE(create_retVal != -1, "Thread creation failed, although it shouldn't.")
  }

  for(int i = 0; i < number_of_threads; i++) {
    pthread_join(threads[i], (void *) &retVal);
    ASSERT_TRUE(retVal != -1, "Thread did not return correct value. (Implicit exit call).")
  }
}

void created_threads_create_even_more_threads()
{
  DEBUG(CREATED_THREADS_CREATING_THREADS, "Starting Testcase\n")

  size_t number_of_threads = 50;
  pthread_t threads[number_of_threads];
  int create_retVal = 0;
  int retVal = 0;

  for(int i = 0; i < number_of_threads; i++) {
    create_retVal = pthread_create(&threads[i], NULL, ((void *(*)(void *)) &function_to_create_more_threads), (void*)number_of_threads);
    ASSERT_TRUE(create_retVal != -1, "Thread creation failed, although it shouldn't.")
  }

  for(int i = 0; i < number_of_threads; i++) {
    pthread_join(threads[i], (void *) &retVal);
    ASSERT_TRUE(retVal != -1, "Thread did not return correct value. (Implicit exit call).")
  }
}

long alter_value(long* value) {
  *value += 3;
  return *value;
}

void access_stack_of_parent()
{
  DEBUG(ACCESS_STACK_OF_PARENT, "Starting Testcase\n")

  pthread_t thread_id;
  long value = 2;
  long retVal = 0;
  pthread_create(&thread_id, 0, PTHREAD_FUNCTION_CAST(&alter_value), &value);
  pthread_join(thread_id, PTHREAD_PARAMETER_CAST(&retVal));
  ASSERT_TRUE(value == 5, "Wrong value on stack of parent")
  ASSERT_TRUE(retVal == 5, "Wrong value has been returned.")
}

void* recursion_and_stack_access(void* values) {
  static long count = 200;
  if(!count--) {
    goto exit;
  }

  pthread_t thread_id;

  long** stack_values = (long**)values;
  ++(*stack_values[0]); // access first threads stack
  ++(*stack_values[0]); // access previous threads stack

  long value = 0;
  stack_values[1] = &value; // set an address in my (current thread) stack
  pthread_create(&thread_id, 0, &recursion_and_stack_access, (void*)&value);

  exit:
  return (void*)count;
}

void recursion_and_stack_access_test()
{
  DEBUG(RECURSION_AND_STACK_ACCESS, "Starting Testcase\n")
  pthread_t thread_id;

  long value = 0;
  long* values[2] = {&value, &value};
  pthread_create(&thread_id, 0, &recursion_and_stack_access, (void*)&values);
}