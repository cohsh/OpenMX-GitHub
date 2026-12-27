#ifndef OPENMX_MIXING_WEIGHT_H
#define OPENMX_MIXING_WEIGHT_H

enum Mixing_Scale { MIX_RESIDUAL, MIX_POTENTIAL };
void Store_Mixing_History(double norm);
double DIIS_Correction(double norm);
double Mixing_Weight_Limit(void);
double Update_Mixing_Weight(double upper, enum Mixing_Scale scale);

#endif
