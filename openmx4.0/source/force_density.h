#ifndef OPENMX_FORCE_DENSITY_H
#define OPENMX_FORCE_DENSITY_H

/* Complex matrix indexed by spin component, row and column. */
typedef dcomplex ***SpinOrbitalBlock;

/* Owned blocks are read through the caller's density matrices. Only
   the additional first-neighbor atoms need private matrix storage. */
typedef struct {
  double *****real;
  double *****imag;
} ForceDensity;

ForceDensity Prepare_Force_Density(double *****local, int constraint, int report);
void Free_Force_Density(ForceDensity density);
void Prepare_Force_Overlap(double *****kinetic, double *****overlap);

/* The radial derivative acts on one endpoint. The second endpoint
   uses the transposed matrix with the original spin convention. */
static inline void Add_Projector_Gradient(int atom, int h, int pair, int spins,
                                          int rows, int cols, double dx, double dy, double dz,
                                          dcomplex ***x, dcomplex ***y, dcomplex ***z,
                                          dcomplex *****stress, const double *offset)
{
  double slope[] = {dx, dy, dz};
  dcomplex ***gradient[] = {x, y, z};
  int complex_spin = SpinP_switch==3 && SO_switch==1;
  for (int s=0; s<spins; s++){
    for (int i=0; i<rows; i++){
      for (int j=0; j<cols; j++){
        int a = h ? j : i;
        int b = h ? i : j;
        double real = HNL[s][atom][pair][a][b];
        double imag = complex_spin ? iHNL[s][atom][pair][a][b] : 0.0;
        for (int axis=0; axis<3; axis++){
          dcomplex *v = &gradient[axis][s][i][j];
          v->r += real*slope[axis];
          if (complex_spin) v->i += imag*slope[axis];
          if (stress && !h){
            for (int d=0; d<3; d++){
              dcomplex *w = &stress[s][axis+1][d+1][i][j];
              w->r += real*slope[axis]*offset[d];
              if (complex_spin) w->i += imag*slope[axis]*offset[d];
            }
          }
        }
      }
    }
  }
}

#endif
