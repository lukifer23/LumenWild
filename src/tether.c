// Lumenwild wired adapter. No login automation, command execution or permanent
// service. A foreground serial device session tunnels one game connection to
// loopback.
#define _DEFAULT_SOURCE
#define _DARWIN_C_SOURCE
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <termios.h>
#include <unistd.h>
static struct termios oldterm, oldline;
static int notify_peer;
static int restoreterm, restoreline, linkfd = 0;
static volatile sig_atomic_t stopped;
static void stop(int sig) {
  (void)sig;
  stopped = 1;
}
static void cleanup(void) {
  if (restoreline)
    tcsetattr(linkfd, TCSANOW, &oldline);
  if (restoreterm)
    tcsetattr(0, TCSANOW, &oldterm);
}
static int raw(int fd, struct termios *old) {
  struct termios t;
  if (tcgetattr(fd, old))
    return 0;
  t = *old;
  cfmakeraw(&t);
  t.c_cflag |= CLOCAL | CREAD;
  cfsetispeed(&t, B115200);
  cfsetospeed(&t, B115200);
  return tcsetattr(fd, TCSANOW, &t) == 0;
}
static int push(int fd, const void *b, size_t n) {
  const unsigned char *p = b;
  while (n && !stopped) {
    struct pollfd w = {fd, POLLOUT, 0};
    if (poll(&w, 1, 3000) <= 0)
      return 0;
    ssize_t a = write(fd, p, n);
    if (a < 0 && (errno == EINTR || errno == EWOULDBLOCK))
      continue;
    if (a <= 0)
      return 0;
    p += a;
    n -= a;
  }
  return !n;
}
static int local(int host) {
  int port=host ? 36470 : 36471;
  // Independent guest endpoints can coexist on a single test host.
  const char *value=getenv("LW_TETHER_PORT");
  if (!host && value) {
    char *end;
    long n=strtol(value,&end,10);
    if (*end || n<1024 || n>65535 || n==36470) return -1;
    port=(int)n;
  }
  struct sockaddr_in a = {.sin_family = AF_INET,
                          .sin_port = htons(port),
                          .sin_addr = {.s_addr = htonl(INADDR_LOOPBACK)}};
  int fd = socket(AF_INET, SOCK_STREAM, 0), yes = 1;
  if (fd < 0)
    return -1;
  setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
  setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof yes);
  if (host ? connect(fd, (void *)&a, sizeof a)
           : (bind(fd, (void *)&a, sizeof a) || listen(fd, 1))) {
    close(fd);
    return -1;
  }
  return fd;
}
static int digit(char c) {
  return c >= '0' && c <= '9'   ? c - '0'
         : c >= 'a' && c <= 'f' ? c - 'a' + 10
                                : -1;
}
// A session is one game connection. With --stay the handheld keeps
// listening after a session ends, so leaving, a crash or a restarted host
// needs nothing typed on the console. Both ends then close with LWCLOSE.
// The handheld ignores everything between its LWOPEN and the host's
// LWLINK, because those lines still belong to the session before.
static int run(int host, int manual, int stay) {
  int serial = host ? linkfd : 1, door = host ? -1 : local(0), fd = -1,
      online = 0, linked = 0, ready = !host;
  const char *hello = stay ? "\nLWREADY STAY\n" : "\nLWREADY\n";
  if (!host && (door < 0 || !push(serial, hello, strlen(hello))))
    return 2;
  notify_peer = !host;
  char line[1600];
  int len = 0;
  while (!stopped) {
    struct pollfd f[] = {
        {linkfd, POLLIN, 0}, {online ? fd : door, POLLIN, 0}, {manual ? 0 : -1, POLLIN, 0}};
    int n = poll(f, 3, 1000);
    if (n < 0)
      return stopped ? 0 : 3;
    unsigned char b[768];
    if (f[2].revents) {
      int r = read(0, b, sizeof b);
      if (r <= 0 || memchr(b, 29, r))
        return 0;
      if (!ready && !push(linkfd, b, r))
        return 4;
    }
    if (f[0].revents) {
      int r = read(linkfd, b, sizeof b);
      if (r <= 0)
        return 4;
      for (int i = 0; i < r; i++) {
        unsigned char c = b[i];
        if (manual && !ready && !push(1, &c, 1))
          return 4;
        if (c == '\r')
          continue;
        if (c != '\n') {
          if (len < 1599)
            line[len++] = c;
          else if (ready)
            return 5;
          continue;
        }
        line[len] = 0;
        int size = len;
        len = 0;
        if (host && (!strcmp(line, "LWREADY") || !strcmp(line, "LWREADY STAY"))) {
          ready = notify_peer = 1;
          stay = line[7] != 0;
          if (manual)
            fprintf(stderr, "\r\nWaiting for USB VIA PC OR MAC on handheld.\r\n");
          continue;
        }
        if (!ready)
          continue;
        if (!strcmp(line, "LWSTOP")) {
          // Acknowledge a handheld-initiated close after all outgoing data.
          notify_peer = host;
          // Lets a computer that lost its place know this was us, and that
          // the shell underneath is the one it signed in to.
          if (stay && !host)
            push(serial, "LWBYE\n", 6);
          return 0;
        }
        if (host && !online && !strcmp(line, "LWOPEN")) {
          fd = local(1);
          if (fd < 0) {
            if (!stay)
              return 6;
            fprintf(stderr, "No game is hosted here yet.\r\n");
            if (!push(serial, "LWDENY\n", 7))
              return 4;
            continue;
          }
          online = 1;
          if (stay && !push(serial, "LWLINK\n", 7))
            return 4;
          if (manual)
            fprintf(stderr, "Game link open.\r\n");
          continue;
        }
        if (stay && !host && online && !strcmp(line, "LWLINK")) {
          linked = 1;
          continue;
        }
        // A close that arrives before the link is from the last session.
        // Only a refusal can end one which has not been linked yet.
        if (stay && (!strcmp(line, "LWCLOSE") || !strcmp(line, "LWDENY"))) {
          if (online && (host || linked == (line[2] == 'C'))) {
            close(fd);
            fd = -1;
            online = linked = 0;
          }
          continue;
        }
        if (!online || !size || (stay && !host && !linked))
          continue;
        if (line[0] != 'L' || !(size & 1) || size > 1537)
          return 5;
        unsigned char out[768];
        for (int j = 1; j < size; j += 2) {
          int hi = digit(line[j]), lo = digit(line[j + 1]);
          if (hi < 0 || lo < 0)
            return 5;
          out[j / 2] = hi * 16 + lo;
        }
        if (!push(fd, out, size / 2)) {
          if (!stay)
            return 7;
          // The game went away or stopped reading. End only its session.
          close(fd);
          fd = -1;
          online = linked = 0;
          if (!push(serial, "LWCLOSE\n", 8))
            return 4;
        }
      }
    }
    // A line handled above may have just ended the session polled here.
    if (f[1].revents && f[1].fd == (online ? fd : door)) {
      if (!online) {
        fd = accept(door, NULL, NULL);
        if (!stay) {
          close(door);
          door = -1;
        }
        if (fd < 0 || !push(serial, "LWOPEN\n", 7))
          return 7;
        int yes = 1;
        setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof yes);
        online = 1;
        continue;
      }
      int r = read(fd, b, sizeof b);
      if (r <= 0 && stay) {
        close(fd);
        fd = -1;
        online = linked = 0;
        if (!push(serial, "LWCLOSE\n", 8))
          return 4;
        continue;
      }
      if (r <= 0)
        return r < 0 ? 7 : 0;
      char out[1540], *h = "0123456789abcdef";
      out[0] = 'L';
      for (int i = 0; i < r; i++) {
        out[1 + 2 * i] = h[b[i] >> 4];
        out[2 + 2 * i] = h[b[i] & 15];
      }
      out[2 * r + 1] = '\n';
      if (!push(serial, out, 2 * r + 2))
        return 4;
    }
  }
  return 0;
}
// Keep in-flight frames out of the login shell. A legacy or disconnected
// host may never acknowledge, so cap the drain even under continuous input.
static void drain_link(void) {
  char tail[7] = {0}, data[1024];
  for (int i = 0; i < 256; i++) {
    struct pollfd input = {linkfd, POLLIN, 0};
    if (poll(&input, 1, 500) <= 0)
      break;
    int n = read(linkfd, data, sizeof data);
    if (n <= 0)
      break;
    for (int j = 0; j < n; j++) {
      memmove(tail, tail + 1, sizeof tail - 1);
      tail[6] = data[j];
      if (!memcmp(tail, "LWSTOP\n", sizeof tail))
        return;
    }
  }
  tcflush(linkfd, TCIFLUSH);
}
int main(int argc, char **argv) {
  if (argc > 2)
    return 2;
  int stay = argc == 2 && !strcmp(argv[1], "--stay");
  int host = argc == 2 && !stay, manual = host && strcmp(argv[1], "--hostfd");
  if (manual) {
    if (strncmp(argv[1], "/dev/", 5))
      return 2;
    linkfd = open(argv[1], O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (linkfd < 0) {
      perror("serial");
      return 2;
    }
    fprintf(stderr, "Manual serial terminal. Ctrl-] ends the session. Run the "
                    "handheld tether from your shell.\n");
  } else if (!host && (!isatty(0) || !isatty(1)))
    return 2;
  atexit(cleanup);
  signal(SIGPIPE, SIG_IGN);
  signal(SIGTERM, stop);
  signal(SIGHUP, stop);
  signal(SIGINT, stop);
  if (!(restoreline = raw(linkfd, &oldline)))
    return 2;
  if (manual && !(restoreterm = raw(0, &oldterm)))
    return 2;
  int rc = run(host, manual, stay);
  if (notify_peer) {
    stopped = 0;
    if (push(host ? linkfd : 1, "LWSTOP\n", 7) && !host)
      drain_link();
  }
  cleanup();
  restoreterm = restoreline = 0;
  if (host)
    fprintf(stderr, "Serial tunnel closed (%d). 6 means no local game host.\n",
            rc);
  return rc;
}
