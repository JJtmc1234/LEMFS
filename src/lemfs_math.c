/* lemfs_math.c: floor ceil fabs fmod modf sqrt exp log pow sin cos atan2
 * frexp ldexp, for LEMFS.
 *
 * Why: Mes's versions are stubs. Some print "stub" and return nothing useful,
 * and floor() of a negative number is wrong. gawk's int(), %, ^ and sqrt()
 * all depend on these.
 *
 * How: plain textbook methods on ordinary doubles. Each one is a few lines you
 * can read. Accuracy is about 1e-15 relative for ordinary arguments, which is
 * what awk needs. sin and cos lose accuracy for arguments in the millions,
 * because we reduce by subtracting multiples of 2 pi without extra precision.
 *
 * This file needs a TinyCC that reads decimal constants correctly (the one
 * rebuilt at the start of Chapter 28).
 */

#define LF_LN2   0.6931471805599453
#define LF_PI    3.141592653589793

static double lf_nan(void)
{
  double zero = 0.0;
  return zero / zero;
}

static double lf_inf(void)
{
  double big = 1e300;
  return big * big * big;
}

/* True for infinity and NaN. */
static int lf_not_finite(double x)
{
  return x - x != 0.0;
}

double fabs(double x)
{
  return x < 0.0 ? -x : x;
}

double floor(double x)
{
  long long whole;
  double d;
  if (lf_not_finite(x))
    return x;
  /* Above 2^52 every double is already a whole number. */
  if (x >= 4503599627370496.0 || x <= -4503599627370496.0)
    return x;
  whole = (long long) x;          /* the conversion cuts toward zero */
  d = (double) whole;
  return d > x ? d - 1.0 : d;     /* for negatives, step down one */
}

double ceil(double x)
{
  return -floor(-x);
}

double modf(double x, double *int_part)
{
  double whole;
  if (lf_not_finite(x)) {
    *int_part = x;
    return x != x ? x : 0.0;
  }
  whole = x < 0.0 ? ceil(x) : floor(x);
  *int_part = whole;
  return x - whole;
}

/* Remainder of x / y with the sign of x. Done by subtracting y, 2y, 4y...
 * from x, which is exact in binary, so there is no rounding error. */
double fmod(double x, double y)
{
  double r, t;
  int negative = x < 0.0 || (x == 0.0 && 1.0 / x < 0.0);
  if (x != x || y != y || y == 0.0 || lf_not_finite(x))
    return lf_nan();
  if (lf_not_finite(y))
    return x;
  r = fabs(x);
  y = fabs(y);
  while (r >= y) {
    t = y;
    while (t + t <= r)
      t = t + t;
    r = r - t;
  }
  return negative ? -r : r;
}

double ldexp(double x, int e)
{
  while (e > 0) { x = x * 2.0; e--; }
  while (e < 0) { x = x / 2.0; e++; }
  return x;
}

/* Split x into a fraction in [0.5, 1) and a power of two. */
double frexp(double x, int *e)
{
  int n = 0;
  int negative = x < 0.0;
  if (x == 0.0 || lf_not_finite(x)) {
    *e = 0;
    return x;
  }
  if (negative)
    x = -x;
  while (x >= 1.0) { x = x / 2.0; n++; }
  while (x < 0.5)  { x = x * 2.0; n--; }
  *e = n;
  return negative ? -x : x;
}

/* Square root by Newton's method: guess, then average the guess with
 * x / guess, a few times. First scale x into [1, 4) by powers of four, which
 * only changes the exponent, so the scaling loses nothing. */
double sqrt(double x)
{
  double scale = 1.0, guess;
  int i;
  if (x != x)
    return x;
  if (x < 0.0)
    return lf_nan();
  if (x == 0.0 || lf_not_finite(x))
    return x;
  while (x >= 4.0) { x = x / 4.0; scale = scale * 2.0; }
  while (x < 1.0)  { x = x * 4.0; scale = scale / 2.0; }
  guess = (x + 1.0) / 2.0;
  for (i = 0; i < 8; i++)
    guess = (guess + x / guess) / 2.0;
  return guess * scale;
}

/* e to the x. Write x = k ln2 + r with r small, sum the series for e^r
 * (1 + r + r^2/2 + ...), then double the answer k times. */
double exp(double x)
{
  double r, term, sum;
  int k, i;
  if (x != x)
    return x;
  if (x > 709.782712893384)
    return lf_inf();
  if (x < -745.2)
    return 0.0;
  k = (int) (x / LF_LN2 + (x < 0.0 ? -0.5 : 0.5));
  r = x - k * LF_LN2;
  sum = 1.0;
  term = 1.0;
  for (i = 1; i <= 17; i++) {
    term = term * r / i;
    sum = sum + term;
  }
  while (k > 0) { sum = sum * 2.0; k--; }
  while (k < 0) { sum = sum / 2.0; k++; }
  return sum;
}

/* Natural log. Write x = m * 2^e with m near 1, then
 * ln(m) = 2 * (y + y^3/3 + y^5/5 + ...) where y = (m - 1) / (m + 1). */
double log(double x)
{
  double m = x, y, y2, term, sum;
  int e = 0, i;
  if (x != x)
    return x;
  if (x < 0.0)
    return lf_nan();
  if (x == 0.0)
    return -lf_inf();
  if (lf_not_finite(x))
    return x;
  while (m >= 1.4142135623730951) { m = m / 2.0; e++; }
  while (m < 0.7071067811865476)  { m = m * 2.0; e--; }
  y = (m - 1.0) / (m + 1.0);
  y2 = y * y;
  term = y;
  sum = 0.0;
  for (i = 1; i <= 33; i += 2) {
    sum = sum + term / i;
    term = term * y2;
  }
  return 2.0 * sum + e * LF_LN2;
}

/* x to the power y. Whole-number powers use repeated squaring, which is
 * exact when the answer fits. Anything else goes through exp and log. */
double pow(double x, double y)
{
  if (y == 0.0 || x == 1.0)
    return 1.0;
  if (x != x || y != y)
    return lf_nan();
  if (x == 0.0)
    return y < 0.0 ? lf_inf() : 0.0;
  if (y == floor(y) && fabs(y) <= 2147483647.0) {
    long n = (long) fabs(y);
    double result = 1.0, base = x;
    while (n > 0) {
      if (n & 1)
        result = result * base;
      base = base * base;
      n = n >> 1;
    }
    return y < 0.0 ? 1.0 / result : result;
  }
  if (x < 0.0)
    return lf_nan();                /* negative base, fractional power */
  return exp(y * log(x));
}

/* Bring an angle into [-pi, pi] by removing whole turns. */
static double lf_reduce(double x)
{
  double turns = floor(x / (2.0 * LF_PI) + 0.5);
  return x - turns * 2.0 * LF_PI;
}

double sin(double x)
{
  double r, term, sum;
  int i;
  if (lf_not_finite(x))
    return lf_nan();
  r = lf_reduce(x);
  term = r;
  sum = r;
  for (i = 1; i <= 15; i++) {       /* r - r^3/3! + r^5/5! - ... */
    term = -term * r * r / ((2 * i) * (2 * i + 1));
    sum = sum + term;
  }
  return sum;
}

double cos(double x)
{
  double r, term, sum;
  int i;
  if (lf_not_finite(x))
    return lf_nan();
  r = lf_reduce(x);
  term = 1.0;
  sum = 1.0;
  for (i = 1; i <= 16; i++) {       /* 1 - r^2/2! + r^4/4! - ... */
    term = -term * r * r / ((2 * i - 1) * (2 * i));
    sum = sum + term;
  }
  return sum;
}

/* Arc tangent for any t. Fold large t down with atan(t) = pi/2 - atan(1/t),
 * halve the angle twice with t / (1 + sqrt(1 + t^2)), then sum the series. */
static double lf_atan(double t)
{
  double result, t2, term, sum;
  int i, flip = 0, negative = 0;
  if (t < 0.0) { t = -t; negative = 1; }
  if (t > 1.0) { t = 1.0 / t; flip = 1; }
  t = t / (1.0 + sqrt(1.0 + t * t));
  t = t / (1.0 + sqrt(1.0 + t * t));
  t2 = t * t;
  term = t;
  sum = 0.0;
  for (i = 0; i < 12; i++) {
    sum = sum + term / (2 * i + 1);
    term = -term * t2;
  }
  result = 4.0 * sum;
  if (flip)
    result = LF_PI / 2.0 - result;
  return negative ? -result : result;
}

double atan2(double y, double x)
{
  if (x != x || y != y)
    return lf_nan();
  if (x > 0.0)
    return lf_atan(y / x);
  if (x < 0.0)
    return y >= 0.0 ? lf_atan(y / x) + LF_PI : lf_atan(y / x) - LF_PI;
  /* x is zero: straight up, straight down, or nowhere */
  if (y > 0.0)
    return LF_PI / 2.0;
  if (y < 0.0)
    return -LF_PI / 2.0;
  return 0.0;
}
