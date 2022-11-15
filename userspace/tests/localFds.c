#include "fcntl.h"
#include "stdio.h"
#define MESSAGE "Hello World\n"
#define SIZE (sizeof(MESSAGE))

int main()
{
  int fd = open("/usr/new_file", O_CREAT | O_RDWR);

  char send[SIZE] = "fml\n";
  write(fd, send , SIZE);
  close(fd);


  size_t id = fork();

  char receive[SIZE];
  fd = open("/usr/new_file", O_RDWR);
  int ret_val = read(fd, receive, SIZE);

  if (id)
  {
    printf("parent: %s, return: %d\n", receive, ret_val);
  }
  else
  {
    printf("child: %s, return %d\n", receive, ret_val);
  }
}
