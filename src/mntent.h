/* lemfs: Mes libc has no mntent.h. Just enough for coreutils' df and friends. */
#ifndef LEMFS_MNTENT_H
#define LEMFS_MNTENT_H
#include <stdio.h>
#define MOUNTED "/etc/mtab"
#define MNTOPT_RO "ro"
struct mntent { char *mnt_fsname, *mnt_dir, *mnt_type, *mnt_opts; int mnt_freq, mnt_passno; };
FILE *setmntent (const char *file, const char *mode);
struct mntent *getmntent (FILE *fp);
int endmntent (FILE *fp);
char *hasmntopt (const struct mntent *mnt, const char *opt);
#endif
