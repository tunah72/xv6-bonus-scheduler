#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

static void primes(int leftfd) __attribute__((noreturn));

static void
primes(int leftfd)
{
  int prime;
  if (read(leftfd, &prime, sizeof(prime)) != sizeof(prime)) {
    close(leftfd);
    exit(0);
  }

  printf("prime %d\n", prime);

  int right[2];
  if (pipe(right) < 0) {
    printf("primes: pipe failed\n");
    close(leftfd);
    exit(1);
  }

  int pid = fork();
  if (pid < 0) {
    printf("primes: fork failed\n");
    close(leftfd);
    close(right[0]);
    close(right[1]);
    exit(1);
  }

  if (pid == 0) {
    close(right[1]);
    close(leftfd);
    primes(right[0]);
  }

  close(right[0]);

  int val;
  while (read(leftfd, &val, sizeof(val)) == sizeof(val)) {
    if (val % prime != 0) {
      if (write(right[1], &val, sizeof(val)) != sizeof(val)) {
        printf("primes: write failed\n");
        break;
      }
    }
  }

  close(leftfd);
  close(right[1]);
  wait(0);
  exit(0);
}

int
main(int argc, char *argv[])
{
  int p[2];
  if (pipe(p) < 0) {
    printf("primes: pipe failed\n");
    exit(1);
  }

  int pid = fork();
  if (pid < 0) {
    printf("primes: fork failed\n");
    close(p[0]);
    close(p[1]);
    exit(1);
  }

  if (pid == 0) {
    close(p[1]);
    primes(p[0]);
  }

  close(p[0]);
  for (int i = 2; i <= 280; i++) {
    if (write(p[1], &i, sizeof(i)) != sizeof(i)) {
      printf("primes: write failed\n");
      close(p[1]);
      wait(0);
      exit(1);
    }
  }
  close(p[1]);
  wait(0);
  exit(0);
}
