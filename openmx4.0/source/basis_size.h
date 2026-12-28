#ifndef OPENMX_BASIS_SIZE_H
#define OPENMX_BASIS_SIZE_H

/* Each radial function supplies all magnetic components of its shell. */
static inline int Basis_Size(int species, int contracted)
{
  const int *shells = contracted && Cnt_switch ? Spe_Num_CBasis[species] : Spe_Num_Basis[species];
  int size = 0;
  for (int l=0; l<=Spe_MaxL_Basis[species]; l++) size += shells[l]*(2*l+1);
  return size;
}

#endif
