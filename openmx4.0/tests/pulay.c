/* Independent solutions for diagonal Gram matrices and degenerate histories. */
#include <math.h>
#include <stdio.h>
#include "../source/pulay.h"

static int check(enum Pulay_Method method, int n, double a[3][3],
                 int expected_status, const double expected[])
{
  double *rows[] = {a[0], a[1], a[2]};
  double weights[] = {NAN, NAN, NAN};
  int ok = Pulay_Coefficients(n, rows, weights, method);
  if (ok != expected_status) {
    fprintf(stderr, "method %d, n=%d: unexpected status %d\n", method, n, ok);
    return 1;
  }
  for (int i=0; i<n; ++i) {
    if (!isfinite(weights[i]) || fabs(weights[i] - expected[i]) > 2e-12) {
      fprintf(stderr, "method %d, n=%d: c[%d]=%.17g, expected %.17g\n",
              method, n, i, weights[i], expected[i]);
      return 1;
    }
  }
  return 0;
}

int main(void)
{
  /* For orthogonal residuals the weights are proportional to 1/||r_i||^2. */
  double diagonal[3][3] = {{1,0,0}, {0,4,0}, {0,0,9}};
  const double optimum[] = {36.0/49, 9.0/49, 4.0/49};
  double identical[3][3] = {{1,1,1}, {1,1,1}, {1,1,1}};
  double zero_first[3][3] = {{0,0,0}, {0,1,0}, {0,0,1}};
  const double first[] = {1, 0, 0};
  const double fallback[] = {0.1, 0.9, 0};
  enum Pulay_Method methods[] = {PULAY_STANDARD, PULAY_GR, PULAY_HAMILTONIAN};
  int failed = 0;
  for (int i=0; i<3; ++i)
    failed |= check(methods[i], 3, diagonal, 1, optimum);
  failed |= check(PULAY_STANDARD, 1, diagonal, 1, first);
  failed |= check(PULAY_STANDARD, 3, zero_first, 1, first);
  failed |= check(PULAY_STANDARD, 3, identical, 0, fallback);
  failed |= check(PULAY_GR, 3, identical, 0, first);
  /* The Hamiltonian shift also affects the constraint equation. */
  diagonal[0][0] = 100.0;
  const double shifted[] = {1.0/(1.0-1e-13*(100.0+1e-13))};
  failed |= check(PULAY_HAMILTONIAN, 1, diagonal, 1, shifted);
  diagonal[1][1] = NAN;
  failed |= check(PULAY_STANDARD, 3, diagonal, 0, fallback);
  return failed;
}
