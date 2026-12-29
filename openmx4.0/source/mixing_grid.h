#ifndef OPENMX_MIXING_GRID_H
#define OPENMX_MIXING_GRID_H

int Mixing_Grid_Channels(void);

enum Grid_Field { GRID_DENSITY, GRID_TRANSPORT, GRID_POTENTIAL };

typedef struct {
  double ***re, ***im;
  double **res_re, **res_im;
  enum Grid_Field field;
} Grid_History;

Grid_History Density_History(double ***re, double ***im, double **res_re, double **res_im);
void Clear_Grid_Pulay(void);
double Grid_Pulay(int iteration, int *count, double **real_part, double **imag_part, double *coeff);
double Grid_Total_Density(double **re, int k);
void Grid_Kerker_Weights(Grid_History grid, double *weights, int pulay, int enabled);
int Grid_Pulay_Step(int iteration);
double Mix_Grid(Grid_History grid, int iteration, int change, double mix);
void Grid_Inverse3D(Grid_History grid, double **output, double scale);
void Grid_Density_Output(Grid_History grid, double *re, double *im,
                         const double *atom_re, const double *atom_im, double scale);

#endif
