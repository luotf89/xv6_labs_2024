#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/param.h"
#include "user/user.h"

static char buf[256];

int getline() {
  int pos = 0;
  int ret = 0;
  while((ret = read(0, &buf[pos], 1), ret > 0) && buf[pos] != '\n') {
    pos++;
  }
  if (ret == 1) {
    buf[pos] = '\0';
    return 1;
  } else if (ret == 0) {
    buf[pos] = '\0';
    return 0;
  } else {
    return -1;
  }
}


int
main(int argc, char *argv[])
{
  char* tmp[MAXARG] = {0};
  if (argc < 2) {
    fprintf(2, "usage: xargs [cmd] ...\n");
    exit(1);
  }
  int offset = 0;
  int i = 1;
  while(argv[i] != 0) {
    if (strcmp(argv[i], "-n") == 0) {
      i += 2;
      continue;
    }
    tmp[offset++] = argv[i++];
  }
  while(getline() == 1) {
    tmp[offset++] = buf;
    // printf("args: %s\n", tmp[argc]);
    tmp[offset++] = 0;
    int pid = fork();
    if (pid > 0) {
      wait(0);
    } else {
      // int i = 0;
      // while(tmp[i] != 0) {
      //   printf("tmp : %s\n", tmp[i]);
      //   i++;
      // }
      exec(tmp[0], tmp);
    }
  }
  exit(0);
}
