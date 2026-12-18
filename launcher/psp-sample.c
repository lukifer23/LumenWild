#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <sys/syscall.h>
#include <sys/time.h>
#include <ucontext.h>
#include <unistd.h>
#ifdef TEKKO_TRACE
#include <stdatomic.h>
extern _Atomic uint32_t jit_start, jit_base;
static int ops;
#endif
static int fd;
static void record(int sig, siginfo_t *info, void *ctx) {
  int saved = errno;
  uint32_t row[2] = {syscall(SYS_gettid),
                     ((ucontext_t *)ctx)->uc_mcontext.arm_pc};
  write(fd, row, sizeof row);
#ifdef TEKKO_TRACE
  uint32_t pc = row[1], base = jit_base, start = jit_start;
  // Only read the interrupted ARM instruction in this build's 16 MiB JIT.
  if (base && start >= base && pc >= start && pc - base < 0x1000000 &&
      !(pc & 3) && !(((ucontext_t *)ctx)->uc_mcontext.arm_cpsr & 32)) {
    uint32_t sample[] = {pc - base, *(const volatile uint32_t *)(uintptr_t)pc};
    write(ops, sample, sizeof sample);
  }
#endif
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
#ifdef TEKKO_TRACE
  ops = open("/tmp/kt54/session/ops", O_CREAT | O_TRUNC | O_WRONLY | O_APPEND | O_CLOEXEC, 0600);
  if (ops < 0)
    return;
#endif
  fd = open("/tmp/kt54/session/profile",
            O_CREAT | O_TRUNC | O_WRONLY | O_APPEND | O_CLOEXEC, 0600);
  if (fd >= 0 && !sigaction(SIGPROF, &sa, 0))
    setitimer(ITIMER_PROF, &t, 0);
}
