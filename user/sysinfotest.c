#include "kernel/types.h"
#include "kernel/sysinfo.h"
#include "user/user.h"

static void
getsinfo(struct sysinfo *info)
{
  if(sysinfo(info) < 0){
    printf("sysinfotest: sysinfo call failed\n");
    exit(1);
  }
}

static void
test_freemem(void)
{
  struct sysinfo before, after;
  getsinfo(&before);

  void *buf = malloc(4096);
  if(buf == 0){
    printf("sysinfotest: malloc failed\n");
    exit(1);
  }

  getsinfo(&after);
  if(after.freemem >= before.freemem){
    printf("sysinfotest: freemem didn't decrease\n");
    exit(1);
  }

  free(buf);
}

static void
test_nproc(void)
{
  struct sysinfo base, childinfo;
  getsinfo(&base);

  int pid = fork();
  if(pid < 0){
    printf("sysinfotest: fork failed\n");
    exit(1);
  }

  if(pid == 0){
    getsinfo(&childinfo);
    if(childinfo.nproc < base.nproc + 1){
      printf("sysinfotest: nproc didn't increase in child\n");
      exit(1);
    }
    exit(0);
  }

  wait(0);
}

int
main(int argc, char *argv[])
{
  struct sysinfo info;
  getsinfo(&info);

  if(info.freemem == 0){
    printf("sysinfotest: no free memory reported\n");
    exit(1);
  }
  if(info.nproc < 1){
    printf("sysinfotest: invalid nproc %d\n", (int)info.nproc);
    exit(1);
  }

  test_freemem();
  test_nproc();

  printf("sysinfotest: OK\n");
  exit(0);
}
