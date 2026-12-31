/* Values of the basis functions on the real space grid. */
#include <stdio.h>
#include "openmx_common.h"
#include "atom_grid.h"
#include "basis_functions.h"

/* Store the functions of an atom, shifted by a lattice cell, at points of the
   grid that surrounds a local atom. The points are a list of indices to that
   grid or all of it. */
static void fill_rows(Type_Orbs_Grid **rows, int contracted, int atom, int cell,
                      int center, const int *points, int count)
{
  const int global = F_M2G[atom], species = WhatSpecies[global];
  const int functions = contracted ? Spe_Total_CNO[species] : Spe_Total_NO[species];
  double shift[3];
  for (int k=0; k<3; k++)
    shift[k] = Gxyz[global][k+1]+atv[cell][k+1]-Gxyz[M2G[center]][k+1];

#pragma omp parallel for
  for (int p=0; p<count; p++){
    double delta[3], chi[functions];
    atom_grid_displacement(center, points ? points[p] : p, delta);
    for (int k=0; k<3; k++) delta[k] -= shift[k];
    basis_values(species, contracted ? CntCoes[atom] : NULL, delta, chi);
    for (int i=0; i<functions; i++) rows[p][i] = chi[i];
  }
}

double Set_Orbitals_Grid(int Cnt_kind)
{
  double start, finish;
  int rank;
  MPI_Comm_rank(mpi_comm_level1, &rank);
  dtime(&start);
  Global_Cnt_kind = Cnt_kind;

  for (int atom=1; atom<=Matomnum; atom++){
    const int global = M2G[atom];
    double atom_start, atom_finish;
    dtime(&atom_start);
    fill_rows(Orbs_Grid[atom], Cnt_kind, atom, 0, atom, NULL, GridN_Atom[global]);
    dtime(&atom_finish);
    time_per_atom[global] += atom_finish-atom_start;
  }

  /* Remote neighbors have rows only for the overlap points. */
  for (int atom=1; atom<=Matomnum; atom++){
    const int global = M2G[atom];
    for (int h=0; h<=FNAN[global]; h++)
      if (G2ID[natn[global][h]]!=rank)
        fill_rows(Orbs_Grid_FNAN[atom][h], Cnt_kind, F_G2M[natn[global][h]],
                  ncn[global][h], atom, GListTAtoms1[atom][h], NumOLG[atom][h]);
  }

  dtime(&finish);
  return finish-start;
}
