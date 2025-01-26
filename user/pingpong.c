#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

int
main(int argc, char *argv[])
{
  if (argc != 1) {
    fprintf(2, "usage: pingpong\n");
    exit(1);
  }
  int p[2];
  pipe(p);
  char buf[10] = {0};
  int pid = fork();
  if (pid > 0) {
    int len = strlen("ping") + 1;
    if (write(p[1], "ping", len) != len) {
      fprintf(2, "usage: pingpong %d: write failed\n", getpid());
      exit(1);
    }
    close(p[1]);
    wait(0);   // 不用wait的话 父进程的write 会被会进程的read 读到
    if (read(p[0], buf, 10) < 1) {
      fprintf(2, "usage: pingpong %d: read failed \n", getpid());
      exit(1);
    }
    close(p[0]);
    printf("%d: received %s\n", getpid(), buf);
  } else {
    if (read(p[0], buf, 10) < 1) {
      fprintf(2, "usage: pingpong %d: read failed \n", getpid());
      exit(1);
    }
    close(p[0]);
    printf("%d: received %s\n", getpid(), buf);
    int len = strlen("pong") + 1;
    if (write(p[1], "pong", len) != len) {
      fprintf(2, "usage: pingpong %d: write failed\n", getpid());
      exit(1);
    }
    close(p[1]);
  }
  
  exit(0);
}
