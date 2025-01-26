#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

static int buf[280];

void primes(int len) {
  if (len < 1) {
    return;
  }
  int p[2];
  pipe(p);
  int pid = fork();
  if (pid > 0) {
    close(p[0]);
    int actual_len;
    if (actual_len = write(p[1], buf, len), actual_len != len) {
      fprintf(2, "pid: %d write faile expect len: %d but actual_len: %d", getpid(), len, actual_len);
      exit(0);
    }
    close(p[1]);
    wait(0);
  } else {
    close(p[1]);
    int actual_len;
    if (actual_len = read(p[0], buf, 280), actual_len != len) {
      fprintf(2, "pid: %d read faile expect len: %d but actual_len: %d", getpid(), len, actual_len);
      exit(0);
    }
    close(p[0]);
    int prime = buf[0];
    printf("prime %d\n", prime);
    int new_len = 0;
    for (int i = 1; i < len; i++) {
      if (buf[i] % prime != 0) {
        buf[new_len] = buf[i];
        new_len++;
      }
    }
    primes(new_len);
  }
}

int
main(int argc, char *argv[])
{
  if (argc != 1) {
    fprintf(2, "usage: primes\n");
    exit(1);
  }
  int new_len = 0;
  for (int i = 2; i < 280; i++) {
    buf[new_len] = i;
    new_len++;
  }
  primes(new_len);
  exit(0);
}
