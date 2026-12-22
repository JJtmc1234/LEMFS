/* lemfs: just enough termios for coreutils' getpass.c. The functions are
   stubs in lemfs_stub.c that report "not a terminal". */
#ifndef LEMFS_TERMIOS_H
#define LEMFS_TERMIOS_H
typedef unsigned int tcflag_t;
struct termios { tcflag_t c_iflag, c_oflag, c_cflag, c_lflag; unsigned char c_cc[32]; };
#define ISIG 0000001
#define ECHO 0000010
#define ECHOK 0000040
#define ECHONL 0000100
#define TCSAFLUSH 2
int tcgetattr (int fd, struct termios *t);
int tcsetattr (int fd, int how, const struct termios *t);
#endif
