/* lemfs_compat.h: things coreutils expects that Mes libc's headers leave out.
   Forced into every compile with -include. Values are Linux x86. */
#ifndef LEMFS_COMPAT_H
#define LEMFS_COMPAT_H
#include <sys/types.h>
#include <stdint.h>
#include <errno.h>
#include <fcntl.h>
#include <locale.h>
#include <sys/stat.h>
typedef unsigned long nlink_t;
#ifndef EPERM
#define EPERM 1
#endif
#ifndef ENOTEMPTY
#define ENOTEMPTY 39
#endif
#ifndef ENOTTY
#define ENOTTY 25
#endif
#ifndef EROFS
#define EROFS 30
#endif
#ifndef EMLINK
#define EMLINK 31
#endif
#ifndef EBUSY
#define EBUSY 16
#endif
#ifndef ENODEV
#define ENODEV 19
#endif
#ifndef EFBIG
#define EFBIG 27
#endif
#ifndef EDOM
#define EDOM 33
#endif
#ifndef ENOLCK
#define ENOLCK 37
#endif
#ifndef EOVERFLOW
#define EOVERFLOW 75
#endif
#ifndef EOPNOTSUPP
#define EOPNOTSUPP 95
#endif
#ifndef ENOTSUP
#define ENOTSUP 95
#endif
#ifndef O_NONBLOCK
#define O_NONBLOCK 04000
#endif
#ifndef O_NOCTTY
#define O_NOCTTY 0400
#endif
#ifndef O_SYNC
#define O_SYNC 010000
#endif
#ifndef LC_TIME
#define LC_TIME 2
#endif
#ifndef LC_MESSAGES
#define LC_MESSAGES 5
#endif
#ifndef LC_MONETARY
#define LC_MONETARY 4
#endif
#ifndef MB_LEN_MAX
#define MB_LEN_MAX 16
#endif
#ifndef CLOCK_REALTIME
#define CLOCK_REALTIME 0
#endif
#endif
