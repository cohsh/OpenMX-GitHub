#ifndef OPENMX_FORCE_VNA_H
#define OPENMX_FORCE_VNA_H

enum { VNA_PANEL = 8 };
typedef struct {
  double ***axis, ***stress;
  int count;
  Type_DS_VNA (*panel)[VNA_PANEL];
} VNAGradient;

int VNA_Projectors(void);
VNAGradient VNA_Workspace(int tensor);
void VNA_Release(VNAGradient work);
void VNA_Prepare(void);
void VNA_Gradient(VNAGradient work, int center, int atom, int h, int q, double ***stress);

#endif
