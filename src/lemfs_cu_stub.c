/* Two leftovers coreutils' df and su ask for. */
#include <stdio.h>
#include <mntent.h>

/* df asks for the list of mounted filesystems. Ours says "none". */
FILE *setmntent (const char *file, const char *mode) { return fopen (file, mode); }
struct mntent *getmntent (FILE *fp) { return 0; }
int endmntent (FILE *fp) { return 1; }
char *hasmntopt (const struct mntent *mnt, const char *opt) { return 0; }

/* su: not a real crypt. */
char *crypt (const char *key, const char *salt) { return (char *) key; }
