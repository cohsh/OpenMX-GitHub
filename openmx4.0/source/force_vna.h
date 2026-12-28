#ifndef OPENMX_FORCE_VNA_H
#define OPENMX_FORCE_VNA_H

enum { VNA_PANEL = 8 };
typedef Type_DS_VNA VNAPanel[VNA_PANEL];

void VNA_Add(double **block, int rows, int cols, int species,
             Type_DS_VNA **left, Type_DS_VNA **right, VNAPanel *panel);

typedef struct {
  double ***axis, ***stress;
  int count;
  VNAPanel *panel;
} VNAGradient;

int VNA_Projectors(void);
VNAGradient VNA_Workspace(int tensor);
void VNA_Release(VNAGradient work);
void VNA_Prepare(void);
void VNA_Gradient(VNAGradient work, int center, int atom, int h, int q, double ***stress);

#endif
