/**********************************************************************
  Make_FracCoord.c:

     Make_FracCoord.c is a subrutine to generate a file including 
     the fractional coordinates of the system.

  Log of Make_FracCoord.c:

     22/Nov/2007  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
/*  stat section */
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
/*  end stat section */
#include "openmx_common.h"
#include "mpi.h"


static void write_vector(FILE *out, const double vector[4], double scale, int width, int digits)
{
  for (int d=1; d<=3; d++){
    if (d>1) fputc(' ', out);
    fprintf(out, "%*.*f", width, digits, vector[d]*scale);
  }
  fputc('\n', out);
}

static void write_fractional(FILE *out, int atom, int numbered, int indent)
{
  Cell_Output_Fractional(atom);
  if (numbered) fprintf(out, "%6d   ", atom);
  if (indent) fputc(' ', out);
  fprintf(out, "%4s%s", SpeName[WhatSpecies[atom]], numbered ? "   " : " ");
  write_vector(out, Cell_Gxyz[atom], 1.0, 18, 14);
}

void Make_FracCoord(char *file)
{
  int Gc_AN;
  int numprocs,myid,ID,tag=999;
  char fname1[YOUSO10];
  FILE *fp;

  MPI_Status stat;
  MPI_Request request;

  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);

  if (myid==Host_ID){

    sprintf(fname1,"%s%s.frac",filepath,filename);

    if ((fp = fopen(fname1,"w")) != NULL){

      fprintf(fp,"\n");
      fprintf(fp,"***********************************************************\n");
      fprintf(fp,"***********************************************************\n");
      fprintf(fp,"       Fractional coordinates of the final structure       \n");
      fprintf(fp,"***********************************************************\n");
      fprintf(fp,"***********************************************************\n\n");

      for (Gc_AN=1; Gc_AN<=atomnum; Gc_AN++) write_fractional(fp, Gc_AN, 1, 0);

      fclose(fp);
    }
  }

}

/* Both Wannier interfaces use the same lattice and fractional coordinates.
   Preserve the precision and spacing of each interface's input file. */
void Write_Wannier_Cell(FILE *out, double length_unit, int detailed)
{
  fprintf(out, "begin unit_cell_cart\nAng\n");
  for (int i=1; i<=3; i++){
    if (detailed) fprintf(out, "  ");
    write_vector(out, tv[i], length_unit, detailed ? 18 : 0, detailed ? 12 : 6);
  }
  fprintf(out, "end unit_cell_cart\n%sbegin atoms_frac\n", detailed ? "\n" : "");
  for (int atom=1; atom<=atomnum; atom++) write_fractional(out, atom, 0, detailed);
  fprintf(out, "end atoms_frac\n");
}
