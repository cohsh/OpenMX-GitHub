#ifndef OPENMX_MD_CELL_H
#define OPENMX_MD_CELL_H

/* OpenMX stores lattice and cofactor vectors as rows starting at one. */
double Dot_Product(double a[4], double b[4]);

static inline void MD_CellProduct(const double left[4][4], const double right[4][4],
                                  double result[4][4])
{
  for (int i=1; i<=3; i++){
    for (int j=1; j<=3; j++){
      double value = 0.0;
      for (int k=1; k<=3; k++) value += left[i][k]*right[k][j];
      result[i][j] = value;
    }
  }
}

static inline void MD_MetricRate(double basis[4][4], double rate[4][4], double result[4][4])
{
  for (int i=1; i<=3; i++){
    for (int j=i; j<=3; j++){
      result[i][j] = Dot_Product(rate[i], basis[j]) + Dot_Product(basis[i], rate[j]);
      result[j][i] = result[i][j];
    }
  }
}

/* Contract the lattice velocities with the initial cofactor metric
   for Wentzcovitch, or the identity for Parrinello-Rahman. */
static inline double MD_CellSpeedSquared(double velocity[4][4], double metric[4][4])
{
  double value = 0.0;
  for (int i=1; i<=3; i++){
    if (metric){
      for (int j=1; j<=3; j++) value += Dot_Product(velocity[i], velocity[j])*metric[i][j];
    }
    else value += Dot_Product(velocity[i], velocity[i]);
  }
  return value;
}

#endif
