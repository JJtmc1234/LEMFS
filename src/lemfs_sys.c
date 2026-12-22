/* lemfs_sys.c: small system-call wrappers and stubs that real programs ask for.
 *
 * Why: Mes's libc either lacks these or has stubs that return 0 and lie.
 * Each one here is real where a real answer is a single Linux system call,
 * and an honest "no" where it is not.
 */
#include <mes/lib.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/wait.h>

/* Mes errno.h lacks these two. */
#ifndef EPERM
#define EPERM 1
#endif
#ifndef ENOTTY
#define ENOTTY 25
#endif

/* Linux x86 (32-bit) system call numbers. */
#define LF_SYS_sync    36
#define LF_SYS_umask   60
#define LF_SYS_utime   30
#define LF_SYS_uname  122

int umask (int mask)
{
  return (int) _sys_call1 (LF_SYS_umask, (long) mask);
}

int uname (struct utsname *u)
{
  return (int) _sys_call1 (LF_SYS_uname, (long) u);
}

void sync (void)
{
  _sys_call1 (LF_SYS_sync, 0);
}

/* utime takes a pointer to two time_t values: access time, modification time. */
int utime (const char *path, const void *times)
{
  return (int) _sys_call2 (LF_SYS_utime, (long) path, (long) times);
}

int getpagesize (void)
{
  return 4096;
}

/* C locale only. */
int strcoll (const char *a, const char *b)
{
  return strcmp (a, b);
}

int settimeofday (const void *tv, const void *tz)
{
  errno = EPERM;
  return -1;
}

/* A plain linear congruential generator (the one in the C standard's
 * example). Mes's rand() always returned 0. */
static unsigned long lf_seed = 1;

void srand (unsigned seed)
{
  lf_seed = seed;
}

int rand (void)
{
  lf_seed = lf_seed * 1103515245UL + 12345UL;
  return (int) ((lf_seed >> 16) & 0x7fff);
}

/* Mes's putenv() does nothing. Ours replaces or appends in a heap copy of
 * the environment, which is what the standard allows. */
extern char **environ;

int putenv (char *entry)
{
  static int copied = 0;
  size_t n = 0, len = 0, i;
  char **e;
  char *eq = strchr (entry, '=');
  if (eq == 0)
    return -1;
  len = (size_t) (eq - entry);
  while (environ[n])
    n++;
  for (i = 0; i < n; i++)
    if (strncmp (environ[i], entry, len) == 0 && environ[i][len] == '=') {
      environ[i] = entry;
      return 0;
    }
  e = (char **) malloc ((n + 2) * sizeof (char *));
  if (e == 0)
    return -1;
  for (i = 0; i < n; i++)
    e[i] = environ[i];
  e[n] = entry;
  e[n + 1] = 0;
  if (copied)
    free (environ);
  copied = 1;
  environ = e;
  return 0;
}

/* system(): fork, run /bin/sh -c, wait. Mes's returned 0 without running anything. */
int system (const char *cmd)
{
  int status = 0;
  pid_t pid;
  if (cmd == 0)
    return 1;
  pid = fork ();
  if (pid < 0)
    return -1;
  if (pid == 0) {
    char *argv[4];
    argv[0] = "sh";
    argv[1] = "-c";
    argv[2] = (char *) cmd;
    argv[3] = 0;
    execve ("/bin/sh", argv, environ);
    _exit (127);
  }
  waitpid (pid, &status, 0);
  return status;
}

/* Terminal control: we have no way to ask, so say "not a terminal". */
struct termios;
int tcgetattr (int fd, struct termios *t) { errno = ENOTTY; return -1; }
int tcsetattr (int fd, int how, const struct termios *t) { errno = ENOTTY; return -1; }

/* Password database: bash and coreutils call this to close it. */
void endpwent (void) { }
