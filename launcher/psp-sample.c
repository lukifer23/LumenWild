#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <ucontext.h>
#include <unistd.h>
static int fd;
static void record(int sig, siginfo_t *info, void *ctx) {
  int saved = errno;
  uint32_t row[2] = {syscall(SYS_gettid),
                     ((ucontext_t *)ctx)->uc_mcontext.arm_pc};
  write(fd, row, sizeof row);
  errno = saved;
}
__attribute__((constructor)) static void begin(void) {
  struct sigaction sa = {.sa_sigaction = record,
                         .sa_flags = SA_RESTART | SA_SIGINFO},
                   old;
  struct itimerval t = {{0, 10000}, {0, 10000}}, prev;
  if (sigaction(SIGPROF, 0, &old) || old.sa_handler != SIG_DFL ||
      getitimer(ITIMER_PROF, &prev) || prev.it_value.tv_sec ||
      prev.it_value.tv_usec)
    return;
  fd = open("/tmp/kt54/session/profile",
            O_CREAT | O_TRUNC | O_WRONLY | O_APPEND | O_CLOEXEC, 0600);
  if (fd >= 0 && !sigaction(SIGPROF, &sa, 0))
    setitimer(ITIMER_PROF, &t, 0);
}
