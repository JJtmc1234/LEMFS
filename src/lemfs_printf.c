/* lemfs_printf.c: vsnprintf, snprintf, vsprintf and sprintf for LEMFS.
 *
 * Why this file exists: the Mes C library's vsnprintf cannot print floating
 * point numbers (it prints garbage) and it gets some width and precision
 * combinations wrong. gawk needs both. So Chapter 28 links this file ahead of
 * the library, and its functions win.
 *
 * What it supports: flags - + space # 0, width and precision (digits or *),
 * length letters h hh l ll z j t, and the conversions d i u o x X c s p %
 * and e E f F g G.
 *
 * What it does not do: digits beyond about 15 significant ones are close, not
 * exact, because it works with ordinary doubles and no big numbers. A real
 * C library prints the exact binary value. Fine for awk. Not fine for a
 * numerical analysis class.
 */

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

typedef unsigned long long lf_u64;

/* Fetching a double or a long long from "...".
 *
 * Normally that is just va_arg. But Mes's stdarg.h only knows how to hand out
 * one 4-byte word per argument, so a double (8 bytes on the 32-bit stack)
 * arrives as half a number. This is the real reason Mes printf prints garbage
 * for %f. On 32-bit TinyCC we step over the 8 bytes ourselves. The argument
 * pointer is a plain char pointer there, and 32-bit arguments sit back to back
 * with no gaps. */
#if defined(__TINYC__) && defined(__i386__)
#define LF_VA_DOUBLE(ap)      (*(double *) ((ap = (ap) + 8) - 8))
#define LF_VA_WIDE(ap, type)  (*(type *) ((ap = (ap) + 8) - 8))
#else
#define LF_VA_DOUBLE(ap)      va_arg(ap, double)
#define LF_VA_WIDE(ap, type)  va_arg(ap, type)
#endif

/* ---------------------------------------------------------------- output */

/* Where characters go: a buffer with a size, and a count of every character
 * that WOULD have been written (that count is vsnprintf's return value). */
struct lf_sink {
  char *buf;
  size_t size;
  size_t count;
};

static void lf_put(struct lf_sink *s, char c)
{
  if (s->size > 0 && s->count < s->size - 1)
    s->buf[s->count] = c;
  s->count++;
}

static void lf_put_repeat(struct lf_sink *s, char c, int n)
{
  while (n-- > 0)
    lf_put(s, c);
}

static void lf_put_text(struct lf_sink *s, const char *text, int len)
{
  int i;
  for (i = 0; i < len; i++)
    lf_put(s, text[i]);
}

/* One finished conversion: [spaces] prefix [zeros] body [spaces].
 * The prefix is a sign or 0x, which has to come before any zero padding. */
static void lf_put_field(struct lf_sink *s, const char *prefix, int prefix_len,
                      const char *body, int body_len,
                      int width, int left, int zero_pad)
{
  int pad = width - prefix_len - body_len;
  if (pad < 0)
    pad = 0;
  if (!left && !zero_pad)
    lf_put_repeat(s, ' ', pad);
  lf_put_text(s, prefix, prefix_len);
  if (!left && zero_pad)
    lf_put_repeat(s, '0', pad);
  lf_put_text(s, body, body_len);
  if (left)
    lf_put_repeat(s, ' ', pad);
}

/* The flags and sizes of one % conversion, filled in by the parser. */
struct lf_spec {
  int left, plus, space, alt, zero;   /* - + space # 0 */
  int width;                          /* -1 = none */
  int prec;                           /* -1 = none */
};

/* -------------------------------------------------------------- integers */

static void lf_format_integer(struct lf_sink *s, struct lf_spec *sp, lf_u64 value,
                           int negative, int base, int upper, int is_signed)
{
  char digits[80];
  char prefix[4];
  int ndig = 0, plen = 0, i;
  const char *alphabet = upper ? "0123456789ABCDEF" : "0123456789abcdef";
  int min_digits = sp->prec;
  int nonzero = (value != 0);

  /* The digits, least significant first. */
  while (value > 0) {
    digits[ndig++] = alphabet[value % base];
    value /= base;
  }
  /* Precision 0 with value 0 prints no digits at all (that is the C rule). */
  if (ndig == 0 && sp->prec != 0)
    digits[ndig++] = '0';
  if (min_digits < 0)
    min_digits = 0;
  /* '#' on octal: make sure the number starts with a 0. */
  if (sp->alt && base == 8 && min_digits <= ndig && (ndig == 0 || digits[ndig - 1] != '0'))
    min_digits = ndig + 1;

  /* Sign or 0x prefix. */
  if (is_signed) {
    if (negative)
      prefix[plen++] = '-';
    else if (sp->plus)
      prefix[plen++] = '+';
    else if (sp->space)
      prefix[plen++] = ' ';
  } else if (sp->alt && base == 16 && nonzero) {
    prefix[plen++] = '0';
    prefix[plen++] = upper ? 'X' : 'x';
  }

  /* Assemble the body: leading zeros up to the precision, then the digits. */
  {
    char body[160];
    int blen = 0;
    for (i = ndig; i < min_digits; i++)
      body[blen++] = '0';
    for (i = ndig - 1; i >= 0; i--)
      body[blen++] = digits[i];
    /* A precision turns off the 0 flag, as in C. */
    lf_put_field(s, prefix, plen, body, blen, sp->width, sp->left,
              sp->zero && sp->prec < 0);
  }
}

/* ---------------------------------------------------------- floating point
 *
 * Plan: turn the double into a string of decimal digits plus a decimal
 * exponent, round that string, then lay it out as e, f or g.
 *
 *   digits "31416", exponent 0   means 3.1416 x 10^0
 *   digits "5",     exponent -3  means 5 x 10^-3 = 0.005
 */

#define LF_MAX_DIGITS 40

/* 10 to the power 2^k, for k = 0..8, by repeated squaring. */
static double lf_ten_to_pow2(int k)
{
  double p = 10.0;
  while (k-- > 0)
    p = p * p;
  return p;
}

/* Scale v into [1, 10) and say how many powers of ten that took. */
static int lf_normalize(double *pv)
{
  double v = *pv;
  int e = 0, k;
  if (v >= 10.0) {
    for (k = 8; k >= 0; k--)
      if (v >= lf_ten_to_pow2(k) * 1.0 && (1 << k) <= 300) {
        v /= lf_ten_to_pow2(k);
        e += 1 << k;
      }
  } else if (v < 1.0) {
    for (k = 8; k >= 0; k--)
      if ((1 << k) <= 300 && v * lf_ten_to_pow2(k) < 10.0) {
        v *= lf_ten_to_pow2(k);
        e -= 1 << k;
      }
  }
  /* Fix up whatever the coarse steps left over. */
  while (v >= 10.0) { v /= 10.0; e++; }
  while (v < 1.0)   { v *= 10.0; e--; }
  *pv = v;
  return e;
}

/* Produce n decimal digits of v (v > 0), truncated, and the exponent. */
static int lf_make_digits(double v, int n, char *out)
{
  int e = lf_normalize(&v), i, d;
  for (i = 0; i < n; i++) {
    d = (int) v;
    if (d > 9) d = 9;
    if (d < 0) d = 0;
    out[i] = (char) ('0' + d);
    v = (v - d) * 10.0;
  }
  return e;
}

/* Round the digit string (n digits) so that only keep digits remain.
 * keep may be 0 or negative. Returns the new exponent, and *plen is the
 * number of digits left in the string (0 means the value rounded to zero;
 * a tiny value rounded up to one unit becomes the single digit "1").
 *
 * C rounds an exact tie (...5000...) to the even neighbour, so 0.5 prints as
 * 0 and 2.5 as 2 with %.0f. We see a tie when the digit after the cut is 5
 * and the few digits after it are all zero. */
static int lf_is_tie(const char *dig, int n, int at)
{
  int i;
  if (at >= n || dig[at] != '5')
    return 0;
  for (i = at + 1; i < n; i++)
    if (dig[i] != '0')
      return 0;
  return 1;
}

static int lf_round_digits(char *dig, int n, int keep, int e, int *plen)
{
  int i, up;
  if (keep < 0) {                 /* far below the last place: all zero */
    *plen = 0;
    return e;
  }
  if (keep == 0) {                /* just below the last place: 0 or 1 unit */
    /* The unit below is 0 (even), so an exact tie rounds down to it. */
    if (n > 0 && dig[0] >= '5' && !lf_is_tie(dig, n, 0)) {
      dig[0] = '1';
      *plen = 1;
      return e + 1;
    }
    *plen = 0;
    return e;
  }
  up = 0;
  if (keep < n && dig[keep] >= '5') {
    if (lf_is_tie(dig, n, keep))
      up = (dig[keep - 1] - '0') % 2;     /* tie: round up only if odd */
    else
      up = 1;
  }
  if (up) {
    for (i = keep - 1; i >= 0; i--) {
      if (dig[i] == '9') {
        dig[i] = '0';
      } else {
        dig[i]++;
        break;
      }
    }
    if (i < 0) {                  /* carried out of the front: 999 -> 1000 */
      dig[0] = '1';
      for (i = 1; i < keep; i++)
        dig[i] = '0';
      e++;
    }
  }
  *plen = keep < n ? keep : n;
  return e;
}

/* lf_digit_at: the digit at position i of the rounded string, zero past its end. */
static char lf_digit_at(const char *dig, int len, int i)
{
  if (i < 0 || i >= len)
    return '0';
  return dig[i];
}

/* Lay out d.ddd e+XX into out; returns its length. */
static int lf_layout_e(char *out, const char *dig, int len, int e, int prec,
                    int alt, int upper)
{
  int n = 0, i;
  int ae = e < 0 ? -e : e;
  out[n++] = lf_digit_at(dig, len, 0);
  if (prec > 0 || alt)
    out[n++] = '.';
  for (i = 1; i <= prec; i++)
    out[n++] = lf_digit_at(dig, len, i);
  out[n++] = upper ? 'E' : 'e';
  out[n++] = e < 0 ? '-' : '+';
  if (ae >= 100)
    out[n++] = (char) ('0' + ae / 100);
  out[n++] = (char) ('0' + (ae / 10) % 10);
  out[n++] = (char) ('0' + ae % 10);
  return n;
}

/* Lay out iii.fff into out; returns its length. */
static int lf_layout_f(char *out, const char *dig, int len, int e, int prec, int alt)
{
  int n = 0, i;
  if (e < 0) {
    out[n++] = '0';
  } else {
    for (i = 0; i <= e; i++)
      out[n++] = lf_digit_at(dig, len, i);
  }
  if (prec > 0 || alt)
    out[n++] = '.';
  for (i = 1; i <= prec; i++)
    out[n++] = lf_digit_at(dig, len, e + i);
  return n;
}

/* Drop trailing zeros after a decimal point (for %g without #). */
static int lf_strip_zeros(char *out, int n)
{
  int i, dot = -1;
  for (i = 0; i < n; i++)
    if (out[i] == '.')
      dot = i;
  if (dot < 0)
    return n;
  /* The exponent part, if any, stays as it is. */
  {
    int end = n;
    for (i = dot; i < n; i++)
      if (out[i] == 'e' || out[i] == 'E') {
        end = i;
        break;
      }
    {
      int stop = end;
      while (stop > dot + 1 && out[stop - 1] == '0')
        stop--;
      if (stop == dot + 1)
        stop = dot;               /* nothing left after the dot: drop it too */
      /* slide the exponent down over the removed zeros */
      for (i = end; i < n; i++)
        out[stop + (i - end)] = out[i];
      return stop + (n - end);
    }
  }
}

static void lf_format_double(struct lf_sink *s, struct lf_spec *sp, double v, char conv)
{
  char out[600];                  /* the finished number, without sign */
  char dig[LF_MAX_DIGITS + 2];
  char prefix[2];
  int plen = 0, n = 0, len = 0, e = 0, ngen, keep;
  int upper = (conv == 'E' || conv == 'F' || conv == 'G');
  int prec = sp->prec;
  int negative = (v < 0.0) || (v == 0.0 && 1.0 / v < 0.0);
  char kind = (char) (conv | 0x20);      /* lower-case e, f or g */
  int nonfinite = 0;

  if (negative)
    v = -v;
  if (v != v) {                          /* NaN */
    const char *t = upper ? "NAN" : "nan";
    for (n = 0; n < 3; n++) out[n] = t[n];
    nonfinite = 1;
    negative = 0;
  } else if (v - v != 0.0) {             /* infinity */
    const char *t = upper ? "INF" : "inf";
    for (n = 0; n < 3; n++) out[n] = t[n];
    nonfinite = 1;
  } else {
    if (prec < 0) prec = 6;
    if (prec > 100) prec = 100;
    if (kind == 'g' && prec == 0) prec = 1;

    if (v == 0.0) {
      /* Zero is the one value with no first digit; all-zero digits work. */
      dig[0] = '0';
      len = 1;
      e = 0;
      if (kind == 'g') {
        /* %g of 0 is "0" (or "0.00000" with #): treat as f with prec-1 */
        n = lf_layout_f(out, dig, len, 0, sp->alt ? prec - 1 : 0, sp->alt);
        if (!sp->alt) n = lf_layout_f(out, dig, len, 0, 0, 0);
      } else if (kind == 'e') {
        n = lf_layout_e(out, dig, len, 0, prec, sp->alt, upper);
      } else {
        n = lf_layout_f(out, dig, len, 0, prec, sp->alt);
      }
    } else {
      /* How many digits to keep depends on the style. */
      if (kind == 'e') {
        keep = prec + 1;
      } else if (kind == 'g') {
        keep = prec;
      } else {
        /* f: we need the exponent first to know where the last place is. */
        double probe = v;
        int pe = lf_normalize(&probe);
        keep = pe + 1 + prec;
      }
      ngen = keep + 4;                /* a few extra digits, to spot ties */
      if (ngen < 1) ngen = 1;
      if (ngen > LF_MAX_DIGITS) ngen = LF_MAX_DIGITS;
      e = lf_make_digits(v, ngen, dig);
      e = lf_round_digits(dig, ngen, keep, e, &len);
      /* If f-style rounding carried into a new leading digit, the string
       * needs no extra work: lf_digit_at() supplies the zeros. */

      if (kind == 'e') {
        n = lf_layout_e(out, dig, len, e, prec, sp->alt, upper);
      } else if (kind == 'f') {
        n = lf_layout_f(out, dig, len, e, prec, sp->alt);
      } else {
        /* %g: e-style when the exponent is below -4 or at least the
         * precision, otherwise f-style with just enough decimals. */
        if (e < -4 || e >= prec) {
          n = lf_layout_e(out, dig, len, e, prec - 1, sp->alt, upper);
        } else {
          n = lf_layout_f(out, dig, len, e, prec - 1 - e, sp->alt);
        }
        if (!sp->alt)
          n = lf_strip_zeros(out, n);
      }
    }
  }

  if (negative)
    prefix[plen++] = '-';
  else if (sp->plus)
    prefix[plen++] = '+';
  else if (sp->space)
    prefix[plen++] = ' ';
  /* Infinity and NaN are never zero-padded. */
  lf_put_field(s, prefix, plen, out, n, sp->width, sp->left,
            sp->zero && !nonfinite);
}

/* ---------------------------------------------------------------- vsnprintf */

int vsnprintf(char *buf, size_t size, const char *fmt, va_list ap)
{
  struct lf_sink sink;
  struct lf_spec sp;
  const char *p = fmt;
  sink.buf = buf;
  sink.size = size;
  sink.count = 0;

  while (*p) {
    int lcount = 0, hcount = 0, big = 0, zsize = 0;
    char conv;

    if (*p != '%') {
      lf_put(&sink, *p++);
      continue;
    }
    p++;                                  /* skip the % */

    /* Flags. */
    sp.left = sp.plus = sp.space = sp.alt = sp.zero = 0;
    for (;; p++) {
      if (*p == '-') sp.left = 1;
      else if (*p == '+') sp.plus = 1;
      else if (*p == ' ') sp.space = 1;
      else if (*p == '#') sp.alt = 1;
      else if (*p == '0') sp.zero = 1;
      else break;
    }

    /* Width. */
    sp.width = -1;
    if (*p == '*') {
      sp.width = va_arg(ap, int);
      if (sp.width < 0) {                 /* a negative * width means left */
        sp.left = 1;
        sp.width = -sp.width;
      }
      p++;
    } else if (*p >= '0' && *p <= '9') {
      sp.width = 0;
      while (*p >= '0' && *p <= '9')
        sp.width = sp.width * 10 + (*p++ - '0');
    }

    /* Precision. */
    sp.prec = -1;
    if (*p == '.') {
      p++;
      sp.prec = 0;
      if (*p == '*') {
        sp.prec = va_arg(ap, int);        /* negative means no precision */
        p++;
      } else {
        while (*p >= '0' && *p <= '9')
          sp.prec = sp.prec * 10 + (*p++ - '0');
      }
    }

    /* Length letters. */
    for (;; p++) {
      if (*p == 'l') lcount++;
      else if (*p == 'h') hcount++;
      else if (*p == 'L') big = 1;
      else if (*p == 'z' || *p == 'j' || *p == 't') zsize = 1;
      else break;
    }

    conv = *p;
    if (conv == 0)
      break;                              /* a lone % at the very end */
    p++;

    switch (conv) {
    case '%':
      lf_put(&sink, '%');
      break;

    case 'c': {
      char c = (char) va_arg(ap, int);
      lf_put_field(&sink, "", 0, &c, 1, sp.width, sp.left, 0);
      break;
    }

    case 's': {
      const char *str = va_arg(ap, const char *);
      int len = 0;
      if (!str)
        str = "(null)";
      while (str[len] && (sp.prec < 0 || len < sp.prec))
        len++;
      lf_put_field(&sink, "", 0, str, len, sp.width, sp.left, 0);
      break;
    }

    case 'p': {
      unsigned long ptr = (unsigned long) va_arg(ap, void *);
      sp.alt = 1;
      sp.prec = -1;
      lf_format_integer(&sink, &sp, (lf_u64) ptr, 0, 16, 0, 0);
      break;
    }

    case 'd': case 'i': {
      long long v;
      if (lcount >= 2 || zsize)
        v = LF_VA_WIDE(ap, long long);
      else if (lcount == 1)
        v = va_arg(ap, long);
      else
        v = va_arg(ap, int);
      if (hcount == 1) v = (short) v;
      if (hcount >= 2) v = (signed char) v;
      lf_format_integer(&sink, &sp, v < 0 ? (lf_u64) (-v) : (lf_u64) v, v < 0, 10, 0, 1);
      break;
    }

    case 'u': case 'o': case 'x': case 'X': {
      lf_u64 v;
      int base = conv == 'o' ? 8 : conv == 'u' ? 10 : 16;
      if (lcount >= 2 || zsize)
        v = LF_VA_WIDE(ap, unsigned long long);
      else if (lcount == 1)
        v = va_arg(ap, unsigned long);
      else
        v = va_arg(ap, unsigned int);
      if (hcount == 1) v = (unsigned short) v;
      if (hcount >= 2) v = (unsigned char) v;
      lf_format_integer(&sink, &sp, v, 0, base, conv == 'X', 0);
      break;
    }

    case 'e': case 'E': case 'f': case 'F': case 'g': case 'G': {
      double v = LF_VA_DOUBLE(ap);
      (void) big;
      lf_format_double(&sink, &sp, v, conv);
      break;
    }

    default:
      /* Unknown conversion: print it as written, so the mistake is visible. */
      lf_put(&sink, '%');
      lf_put(&sink, conv);
      break;
    }
  }

  if (size > 0)
    buf[sink.count < size ? sink.count : size - 1] = 0;
  return (int) sink.count;
}

int vsprintf(char *buf, const char *fmt, va_list ap)
{
  return vsnprintf(buf, (size_t) 0x7fffffff, fmt, ap);
}

int snprintf(char *buf, size_t size, const char *fmt, ...)
{
  va_list ap;
  int n;
  va_start(ap, fmt);
  n = vsnprintf(buf, size, fmt, ap);
  va_end(ap);
  return n;
}

int sprintf(char *buf, const char *fmt, ...)
{
  va_list ap;
  int n;
  va_start(ap, fmt);
  n = vsnprintf(buf, (size_t) 0x7fffffff, fmt, ap);
  va_end(ap);
  return n;
}

/* printf, fprintf and vprintf all end up in vfprintf. Ours formats the whole
 * line into a buffer with vsnprintf above, then writes it out a character at a
 * time. Mes's own vfprintf had the same float problem, so it goes too. */
int vfprintf(FILE *f, const char *fmt, va_list ap)
{
  char small[1024];
  char *buf = small;
  va_list again;
  int n, i;

  va_copy(again, ap);               /* keep a second copy: we may need two tries */
  n = vsnprintf(small, sizeof small, fmt, ap);
  if (n >= (int) sizeof small) {    /* too long for the small buffer: redo it */
    buf = (char *) malloc((size_t) n + 1);
    if (buf == 0)
      return -1;
    vsnprintf(buf, (size_t) n + 1, fmt, again);
  }
  for (i = 0; i < n; i++)
    fputc(buf[i], f);
  if (buf != small)
    free(buf);
  return n;
}
