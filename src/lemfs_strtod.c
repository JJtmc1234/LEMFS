/* lemfs_strtod.c: strtod and atof for LEMFS.
 *
 * Why: Mes's strtod gets most decimal fractions wrong ("4.75" is read as
 * something else). gawk reads every number in its input with strtod.
 *
 * How: read the digits into one big integer (up to 19 digits), count where
 * the decimal point goes, then multiply or divide by a power of ten. When the
 * integer fits in 53 bits and the power of ten is 10^22 or less, both numbers
 * are exact doubles, so the one multiplication or division is correctly
 * rounded. That covers every ordinary number. Longer or wilder numbers are
 * close but can be off in the last digit.
 */

#include <stddef.h>

typedef unsigned long long lf_u64;

static double lf_pow10_exact(int n)      /* 10^n for 0 <= n <= 22, exact */
{
  double p = 1.0;
  while (n-- > 0)
    p = p * 10.0;
  return p;
}

double strtod(const char *text, char **end)
{
  const char *p = text;
  const char *digits_start;
  int negative = 0, any_digits = 0, dec_exp = 0, seen_dot = 0, ndig = 0;
  lf_u64 mant = 0;
  double value;

  while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == '\f' || *p == '\v')
    p++;
  if (*p == '-' || *p == '+') {
    negative = (*p == '-');
    p++;
  }
  digits_start = p;

  /* Digits, with at most one decimal point among them. */
  for (;; p++) {
    if (*p >= '0' && *p <= '9') {
      any_digits = 1;
      if (ndig < 19) {                 /* keep the first 19 significant digits */
        mant = mant * 10 + (lf_u64) (*p - '0');
        if (mant != 0)
          ndig++;
        if (seen_dot)
          dec_exp--;
      } else if (!seen_dot) {
        dec_exp++;                     /* a dropped digit before the point */
      }
    } else if (*p == '.' && !seen_dot) {
      seen_dot = 1;
    } else {
      break;
    }
  }
  if (!any_digits) {                   /* not a number at all */
    if (end)
      *end = (char *) text;
    return 0.0;
  }

  /* Optional exponent: e, optional sign, digits. Only counts if digits follow. */
  if (*p == 'e' || *p == 'E') {
    const char *q = p + 1;
    int eneg = 0, e = 0;
    if (*q == '-' || *q == '+') {
      eneg = (*q == '-');
      q++;
    }
    if (*q >= '0' && *q <= '9') {
      while (*q >= '0' && *q <= '9') {
        if (e < 10000)
          e = e * 10 + (*q - '0');
        q++;
      }
      dec_exp += eneg ? -e : e;
      p = q;
    }
  }
  if (end)
    *end = (char *) p;
  (void) digits_start;

  /* Scale the integer by 10^dec_exp. */
  value = (double) mant;
  if (mant == 0) {
    value = 0.0;
  } else if (dec_exp >= 0) {
    while (dec_exp > 22) {             /* step in exact chunks of 10^22 */
      value *= lf_pow10_exact(22);
      dec_exp -= 22;
      if (value - value != 0.0)        /* overflowed to infinity */
        break;
    }
    value *= lf_pow10_exact(dec_exp > 22 ? 22 : dec_exp);
  } else {
    int k = -dec_exp;
    while (k > 22) {
      value /= lf_pow10_exact(22);
      k -= 22;
      if (value == 0.0)
        break;
    }
    value /= lf_pow10_exact(k > 22 ? 22 : k);
  }
  return negative ? -value : value;
}

double atof(const char *text)
{
  return strtod(text, (char **) 0);
}

/* TinyCC reads float, double and long double literals with these three.
 * Same reading; only the type the answer is handed back in differs. */
float strtof(const char *text, char **end)
{
  return (float) strtod(text, end);
}

long double strtold(const char *text, char **end)
{
  return (long double) strtod(text, end);
}
