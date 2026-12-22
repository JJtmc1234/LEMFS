/* lemfs: tape ioctls for dd. We have no tapes. */
#ifndef LEMFS_MTIO_H
#define LEMFS_MTIO_H
struct mtop { short mt_op; int mt_count; };
struct mtget { short mt_type; long mt_resid, mt_dsreg, mt_gstat, mt_erreg; int mt_fileno, mt_blkno; };
#define MTIOCGET 0x80306d02
#define MTIOCTOP 0x40086d01
#define MTWEOF 5
#define MTFSR 4
#define MTBSR 5
#endif
