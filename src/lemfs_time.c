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

/* strftime: the conversions people actually use, in the C locale and UTC.
 * Anything else is copied through unchanged, so a typo shows up in the output
 * instead of vanishing. */
static const char *lf_day_names[] = { "Sunday", "Monday", "Tuesday", "Wednesday",
                                      "Thursday", "Friday", "Saturday" };
static const char *lf_month_names[] = { "January", "February", "March", "April",
                                        "May", "June", "July", "August",
                                        "September", "October", "November", "December" };

/* Append src to out at position *n, never writing past max. Returns 0 when full. */
static int lf_time_put (char *out, size_t max, size_t *n, const char *src)
{
  while (*src) {
    if (*n + 1 >= max)
      return 0;
    out[(*n)++] = *src++;
  }
  return 1;
}

size_t strftime (char *out, size_t max, const char *fmt, const struct tm *tm)
{
  size_t n = 0;
  char tmp[64];
  const char *s;
  int ok = 1;
  if (max == 0)
    return 0;
  for (; *fmt && ok; fmt++) {
    if (*fmt != '%') {
      tmp[0] = *fmt;
      tmp[1] = 0;
      ok = lf_time_put (out, max, &n, tmp);
      continue;
    }
    fmt++;
    while (*fmt == '-' || *fmt == '_' || *fmt == '0' || *fmt == '^' || *fmt == '#')
      fmt++;                                       /* flags: accepted, ignored */
    if (*fmt == 'E' || *fmt == 'O')
      fmt++;                                       /* modifiers: ignored */
    s = tmp;
    switch (*fmt) {
    case 'a': s = tm->tm_wday >= 0 && tm->tm_wday < 7 ? lf_day_names[tm->tm_wday] : "?";
              sprintf (tmp, "%.3s", s); s = tmp; break;
    case 'A': s = tm->tm_wday >= 0 && tm->tm_wday < 7 ? lf_day_names[tm->tm_wday] : "?"; break;
    case 'b': case 'h':
              s = tm->tm_mon >= 0 && tm->tm_mon < 12 ? lf_month_names[tm->tm_mon] : "?";
              sprintf (tmp, "%.3s", s); s = tmp; break;
    case 'B': s = tm->tm_mon >= 0 && tm->tm_mon < 12 ? lf_month_names[tm->tm_mon] : "?"; break;
    case 'C': sprintf (tmp, "%02d", (tm->tm_year + 1900) / 100); break;
    case 'd': sprintf (tmp, "%02d", tm->tm_mday); break;
    case 'e': sprintf (tmp, "%2d", tm->tm_mday); break;
    case 'H': sprintf (tmp, "%02d", tm->tm_hour); break;
    case 'k': sprintf (tmp, "%2d", tm->tm_hour); break;
    case 'I': sprintf (tmp, "%02d", tm->tm_hour % 12 ? tm->tm_hour % 12 : 12); break;
    case 'l': sprintf (tmp, "%2d", tm->tm_hour % 12 ? tm->tm_hour % 12 : 12); break;
    case 'j': sprintf (tmp, "%03d", tm->tm_yday + 1); break;
    case 'm': sprintf (tmp, "%02d", tm->tm_mon + 1); break;
    case 'M': sprintf (tmp, "%02d", tm->tm_min); break;
    case 'n': strcpy (tmp, "\n"); break;
    case 'p': s = tm->tm_hour < 12 ? "AM" : "PM"; break;
    case 'P': s = tm->tm_hour < 12 ? "am" : "pm"; break;
    case 'S': sprintf (tmp, "%02d", tm->tm_sec); break;
    case 's': { struct tm c = *tm; sprintf (tmp, "%ld", (long) timegm (&c)); } break;
    case 't': strcpy (tmp, "\t"); break;
    case 'u': sprintf (tmp, "%d", tm->tm_wday ? tm->tm_wday : 7); break;
    case 'w': sprintf (tmp, "%d", tm->tm_wday); break;
    case 'y': sprintf (tmp, "%02d", (tm->tm_year + 1900) % 100); break;
    case 'Y': sprintf (tmp, "%d", tm->tm_year + 1900); break;
    case 'z': strcpy (tmp, "+0000"); break;
    case 'Z': strcpy (tmp, "UTC"); break;
    case '%': strcpy (tmp, "%"); break;
    case 'D': case 'x':
              sprintf (tmp, "%02d/%02d/%02d", tm->tm_mon + 1, tm->tm_mday, (tm->tm_year + 1900) % 100); break;
    case 'F': sprintf (tmp, "%d-%02d-%02d", tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday); break;
    case 'R': sprintf (tmp, "%02d:%02d", tm->tm_hour, tm->tm_min); break;
    case 'T': case 'X':
              sprintf (tmp, "%02d:%02d:%02d", tm->tm_hour, tm->tm_min, tm->tm_sec); break;
    case 'r': sprintf (tmp, "%02d:%02d:%02d %s", tm->tm_hour % 12 ? tm->tm_hour % 12 : 12,
                       tm->tm_min, tm->tm_sec, tm->tm_hour < 12 ? "AM" : "PM"); break;
    case 'c': sprintf (tmp, "%.3s %.3s %2d %02d:%02d:%02d %d", lf_day_names[tm->tm_wday % 7],
                       lf_month_names[tm->tm_mon % 12], tm->tm_mday, tm->tm_hour, tm->tm_min,
                       tm->tm_sec, tm->tm_year + 1900); break;
    default:  tmp[0] = '%'; tmp[1] = *fmt; tmp[2] = 0;
              if (*fmt == 0) { fmt--; tmp[1] = 0; }
    }
    ok = lf_time_put (out, max, &n, s);
  }
  if (!ok) {                                       /* did not fit: standard says return 0 */
    out[0] = 0;
    return 0;
  }
  out[n] = 0;
  return n;
}
