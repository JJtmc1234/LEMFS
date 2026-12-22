/* lemfs_time.c: gmtime, localtime, mktime, timegm, ctime, asctime.
 *
 * Why: Mes's versions are stubs. localtime() returns a struct of zeros (so
 * every file date prints as 1900-01-00), mktime() returns 0, and ctime()
 * returns the current time whatever you pass it.
 *
 * How: whole-day arithmetic on the proleptic Gregorian calendar (the
 * "days from civil" method). There are no time zones in LEMFS yet, so
 * localtime is gmtime: everything is UTC.
 */
#include <time.h>
#include <stddef.h>
#include <stdio.h>

#define LF_SECS_PER_DAY 86400L

/* Days since 1970-01-01 for a calendar date. month 1..12. */
static long lf_days_from_civil (long y, int m, int d)
{
  long era, yoe, doy, doe;
  y = m <= 2 ? y - 1 : y;
  era = (y >= 0 ? y : y - 399) / 400;
  yoe = y - era * 400;
  doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

/* The reverse: a day count back to year, month (1..12) and day. */
static void lf_civil_from_days (long z, long *y, int *m, int *d)
{
  long era, doe, yoe, doy, mp;
  z += 719468;
  era = (z >= 0 ? z : z - 146096) / 146097;
  doe = z - era * 146097;
  yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  *y = yoe + era * 400;
  doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  mp = (5 * doy + 2) / 153;
  *d = doy - (153 * mp + 2) / 5 + 1;
  *m = mp < 10 ? mp + 3 : mp - 9;
  if (*m <= 2)
    *y = *y + 1;
}

struct tm *gmtime_r (const time_t *t, struct tm *out)
{
  long secs = (long) *t;
  long days = secs / LF_SECS_PER_DAY;
  long rem = secs % LF_SECS_PER_DAY;
  long y;
  int m, d;
  if (rem < 0) { rem += LF_SECS_PER_DAY; days--; }
  lf_civil_from_days (days, &y, &m, &d);
  out->tm_sec = rem % 60;
  out->tm_min = (rem / 60) % 60;
  out->tm_hour = rem / 3600;
  out->tm_mday = d;
  out->tm_mon = m - 1;
  out->tm_year = y - 1900;
  out->tm_wday = (days + 4) % 7;                 /* 1970-01-01 was a Thursday */
  if (out->tm_wday < 0)
    out->tm_wday += 7;
  out->tm_yday = days - lf_days_from_civil (y, 1, 1);
  out->tm_isdst = 0;
  return out;
}

struct tm *gmtime (const time_t *t)
{
  static struct tm buf;
  return gmtime_r (t, &buf);
}

struct tm *localtime_r (const time_t *t, struct tm *out)
{
  return gmtime_r (t, out);                      /* no time zones: UTC */
}

struct tm *localtime (const time_t *t)
{
  static struct tm buf;
  return gmtime_r (t, &buf);
}

/* tm to seconds. Fields may be out of range (month 14, day 0, ...): they
 * are folded in, which is what mktime is for. */
time_t timegm (struct tm *tm)
{
  long y = tm->tm_year + 1900L;
  long mon = tm->tm_mon;
  long days;
  y += mon / 12;
  mon = mon % 12;
  if (mon < 0) { mon += 12; y--; }
  days = lf_days_from_civil (y, (int) mon + 1, 1) + (tm->tm_mday - 1);
  return (time_t) (days * LF_SECS_PER_DAY + tm->tm_hour * 3600L
                   + tm->tm_min * 60L + tm->tm_sec);
}

time_t mktime (struct tm *tm)
{
  time_t t = timegm (tm);
  gmtime_r (&t, tm);                             /* normalise the fields */
  return t;
}

char *asctime (const struct tm *tm)
{
  static const char *day[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
  static const char *mon[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                               "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
  static char buf[32];
  sprintf (buf, "%s %s %2d %02d:%02d:%02d %d\n", day[tm->tm_wday % 7],
           mon[tm->tm_mon % 12], tm->tm_mday, tm->tm_hour, tm->tm_min,
           tm->tm_sec, tm->tm_year + 1900);
  return buf;
}

char *ctime (const time_t *t)
{
  return asctime (localtime (t));
}
