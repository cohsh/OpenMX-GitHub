/* History and step control shared by the SCF mixing methods. */
#include <stdio.h>
#include "openmx_common.h"
#include "mixing_weight.h"

void Store_Mixing_History(double norm)
{
  for (int i=4; i>0; i--){
    NormRD[i] = NormRD[i-1];
    History_Uele[i] = History_Uele[i-1];
  }
  NormRD[0] = norm;
  History_Uele[0] = Uele;
}

double Mixing_Weight_Limit(void)
{
  if (SCF_RENZOKU==-1) Max_Mixing_weight2 = Max_Mixing_weight;
  else if (SCF_RENZOKU==1000){
    Max_Mixing_weight2 *= 2.0;
    if (Max_Mixing_weight2>0.7) Max_Mixing_weight2 = 0.7;
    SCF_RENZOKU = 0;
  }
  return Max_Mixing_weight2;
}

double Update_Mixing_Weight(double upper, enum Mixing_Scale scale)
{
  int decreasing = NormRD[0]<NormRD[1];
  double proposed;
  if (!decreasing && !(NormRD[1]<NormRD[0])) return Mixing_weight;
  if (scale==MIX_POTENTIAL){
    int same = (int)sgn(History_Uele[0]-History_Uele[1])
            == (int)sgn(History_Uele[1]-History_Uele[2]);
    if (decreasing) proposed = (same ? 1.6 : 1.2)*Mixing_weight;
    else proposed = Mixing_weight/(same ? 1.6 : 2.0);
  }
  else {
    double divisor = decreasing ? NormRD[1]-NormRD[0] : NormRD[1]+NormRD[0];
    proposed = NormRD[1]/largest(divisor, 1.0e-9)*Mixing_weight;
  }

  if (proposed<upper)
    Mixing_weight = Min_Mixing_weight<proposed ? proposed : Min_Mixing_weight;
  else {
    Mixing_weight = upper;
    if (decreasing) SCF_RENZOKU++;
  }
  if (!decreasing) SCF_RENZOKU = -1;
  return Mixing_weight;
}

double DIIS_Correction(double norm)
{
  if (norm>=1.0e-1) return 0.5;
  if (norm>=1.0e-2) return 0.6;
  if (norm>=1.0e-3) return 0.7;
  if (norm>=1.0e-4) return 0.8;
  return 1.0;
}
