/**********************************************************************
  SCF2File.c:

     SCF2File.c is a subroutine to output connectivity, Hamiltonian,
     overlap, and etc. to a binary file, filename.scfout.

  Log of SCF2DFT.c:

     01/July/2003  Released by T.Ozaki 
     17/Sep./2019  Modified by N. Yamaguchi

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <time.h>
#include "openmx_common.h"
#include "tran_variables.h"
#include "mpi.h"
#include "orbital_integrals.h"
#include "pair_blocks.h"

#define MAX_LINE_SIZE 256

/* Added by N. Yamaguchi ***/
#define SCFOUT_VERSION 3
/* ***/

static void Output( FILE *fp, char *inputfile );

/* Added by N. Yamaguchi ***/
int order_max=1;
/* ***/

void SCF2File(char *mode, char *inputfile)
{
  char fname[YOUSO10];
  FILE *fp;
  int numprocs,myid;
  int succeed_open;
  char buf[fp_bsize];          /* setvbuf */

  /* MPI */
  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);

  /* write a file */

  if ( strcasecmp(mode,"write")==0 ) {
    sprintf(fname,"%s%s.scfout",filepath,filename);

    if (myid==Host_ID){

      if ((fp = fopen(fname,"w")) != NULL){

	setvbuf(fp,buf,_IOFBF,fp_bsize);  /* setvbuf */
	succeed_open = 1;
      }
      else {
	succeed_open = 0;
	printf("Failure of making the scfout file (%s).\n",fname);
      }
    }

    MPI_Bcast(&succeed_open, 1, MPI_INT, Host_ID, mpi_comm_level1);

    if (succeed_open==1){
      if (myid==Host_ID) printf("Save the scfout file (%s)\n",fname);

      Output( fp, inputfile );

      if (myid==Host_ID) fclose(fp);
    } 
  }

}




static void Output( FILE *fp, char *inputfile )
{
  int ct_AN,i;
  int wan1,TNO1,spin,Rn,count;
  int i_vec[20],*p_vec;
  int numprocs,myid;
  double d_vec[20];
  FILE *fp_inp;
  char strg[MAX_LINE_SIZE];
  char buf[fp_bsize];          /* setvbuf */

  /* MPI */
  MPI_Comm_size(mpi_comm_level1,&numprocs);
  MPI_Comm_rank(mpi_comm_level1,&myid);

  /***************************************************************
                     information of connectivity
  ****************************************************************/

  if (myid==Host_ID){

    /****************************************************
       atomnum
       spinP_switch
       version (added by N. Yamaguchi)
    ****************************************************/

    i = 0;
    i_vec[0] = atomnum;

    /* Disabled by N. Yamaguchi
     * i_vec[1] = SpinP_switch;
     */

    /* Added by N. Yamaguchi ***/
    int version=SCFOUT_VERSION;
    i_vec[1]=SpinP_switch+4*version;
    /* ***/

    i_vec[2] = Catomnum;
    i_vec[3] = Latomnum;
    i_vec[4] = Ratomnum;
    i_vec[5] = TCpyCell;

    fwrite(i_vec,sizeof(int),6,fp);

    /****************************************************
      order_max (added by N. Yamaguchi for HWC)
     ****************************************************/

    i_vec[0]=order_max;
    fwrite(i_vec,sizeof(int),1,fp);

    /****************************************************
                       atv[Rn][4]
    ****************************************************/

    for (Rn=0; Rn<=TCpyCell; Rn++){
      fwrite(atv[Rn],sizeof(double),4,fp);
    }

    /****************************************************
                       atv_ijk[Rn][4]
    ****************************************************/

    for (Rn=0; Rn<=TCpyCell; Rn++){
      fwrite(atv_ijk[Rn],sizeof(int),4,fp);
    }

    /****************************************************
                 # of orbitals in each atom
    ****************************************************/

    p_vec = (int*)malloc(sizeof(int)*atomnum);
    for (ct_AN=1; ct_AN<=atomnum; ct_AN++){
      wan1 = WhatSpecies[ct_AN];
      TNO1 = Spe_Total_CNO[wan1];
      p_vec[ct_AN-1] = TNO1;
    }
    fwrite(p_vec,sizeof(int),atomnum,fp);
    free(p_vec);

    /****************************************************
     FNAN[]:
     number of first nearest neighbouring atoms
    ****************************************************/

    p_vec = (int*)malloc(sizeof(int)*atomnum);
    for (ct_AN=1; ct_AN<=atomnum; ct_AN++){
      p_vec[ct_AN-1] = FNAN[ct_AN];
    }
    fwrite(p_vec,sizeof(int),atomnum,fp);
    free(p_vec);

    /****************************************************
      natn[][]:
      grobal index of neighboring atoms of an atom ct_AN
     ****************************************************/

    for (ct_AN=1; ct_AN<=atomnum; ct_AN++){
      fwrite(natn[ct_AN],sizeof(int),FNAN[ct_AN]+1,fp);
    }

    /****************************************************
      ncn[][]:
      grobal index for cell of neighboring atoms
      of an atom ct_AN
    ****************************************************/

    for (ct_AN=1; ct_AN<=atomnum; ct_AN++){
      fwrite(ncn[ct_AN],sizeof(int),FNAN[ct_AN]+1,fp);
    }

    /****************************************************
      tv[4][4]:
      unit cell vectors in Bohr
    ****************************************************/

    fwrite(tv[1],sizeof(double),4,fp);
    fwrite(tv[2],sizeof(double),4,fp);
    fwrite(tv[3],sizeof(double),4,fp);

    /****************************************************
      rtv[4][4]:
      reciprocal unit cell vectors in Bohr^{-1}
    ****************************************************/

    fwrite(rtv[1],sizeof(double),4,fp);
    fwrite(rtv[2],sizeof(double),4,fp);
    fwrite(rtv[3],sizeof(double),4,fp);

    /****************************************************
      Gxyz[][1-3]:
      atomic coordinates in Bohr
    ****************************************************/

    for (ct_AN=1; ct_AN<=atomnum; ct_AN++){
      fwrite(Gxyz[ct_AN],sizeof(double),4,fp);
    }

  } /* if (myid==Host_ID) */

  /***************************************************************
                         Hamiltonian matrix 
  ****************************************************************/

  for (spin=0; spin<=SpinP_switch; spin++){
    write_pair_blocks(fp, 1, Cnt_switch==0 ? &H[spin] : &CntH[spin]);
  }

  /***************************************************************
                                  iHNL
  ****************************************************************/

  if ( SpinP_switch==3 ){

    for (spin=0; spin<List_YOUSO[5]; spin++) write_pair_blocks(fp, 1, &iHNL[spin]);
  }

  /***************************************************************
                          overlap matrix 
  ****************************************************************/

  write_pair_blocks(fp, 1, Cnt_switch==0 ? &OLP[0] : &CntOLP[0]);

  /***************************************************************
    overlap matrix with position operator (added by N. Yamaguchi)
  ****************************************************************/

  int direction, order;
  double ****position[order_max][3], ****momentum[3];

  for (order=0; order<order_max; order++) position_integrals(order+1, position[order]);
  for (direction=0; direction<3; direction++){
    for (order=0; order<order_max; order++){
      write_pair_blocks(fp, 1, &position[order][direction]);
      free(position[order][direction]);
    }
  }

  /***************************************************************
               overlap matrix with momentum operator
  ****************************************************************/

  gradient_integrals(momentum);
  for (direction=0; direction<3; direction++){
    write_pair_blocks(fp, 1, &momentum[direction]);
    free(momentum[direction]);
  }

  /***************************************************************
                  DM and iDM: density matrix

    DM_{alpha,alpha} = CDM[0] + I*iDM[0]
    DM_{alpha,beta} = CDM[2] + I*CDM[3]
    DM_{beta,alpha} = CDM[2] - I*CDM[3]
    DM_{beta,beta} = CDM[1] + I*iDM[1]
  ****************************************************************/

  /* DM */

  for (spin=0; spin<=SpinP_switch; spin++) write_pair_blocks(fp, 1, &DM[0][spin]);

  /* iDM */

  for (spin=0; spin<2; spin++) write_pair_blocks(fp, 1, &iDM[0][spin]);

  if (myid==Host_ID){

    /****************************************************
        Solver
    ****************************************************/

    if (PeriodicGamma_flag==1)  i_vec[0] = 3;
    else                        i_vec[0] = Solver;
    fwrite(i_vec,sizeof(int),1,fp);

    /****************************************************
        ChemP
        Electronic Temp
        dipole moment (x, y, z) from core charge
        dipole moment (x, y, z) from back ground charge
    ****************************************************/

    d_vec[0] = ChemP;
    d_vec[1] = E_Temp*eV2Hartree;
    d_vec[2] = dipole_moment[1][1]; 
    d_vec[3] = dipole_moment[1][2];
    d_vec[4] = dipole_moment[1][3];
    d_vec[5] = dipole_moment[3][1];
    d_vec[6] = dipole_moment[3][2];
    d_vec[7] = dipole_moment[3][3];
    d_vec[8] = Total_Num_Electrons;
    d_vec[9] = Total_SpinS;
    fwrite(d_vec,sizeof(double),10,fp);
  }

  /****************************************************
      input file
  ****************************************************/

  if (myid==Host_ID){
    
    /* Added by N. Yamaguchi ***/
    if (strcmp(inputfile,"\0")==0) {
      return;
    }
    /* ***/

    /* find the number of lines in the input file */

    if ((fp_inp = fopen(inputfile,"r")) != NULL){

      setvbuf(fp_inp,buf,_IOFBF,fp_bsize);  /* setvbuf */
      count = 0;
      /* fgets gets a carriage return */
      while( fgets(strg, MAX_LINE_SIZE, fp_inp ) != NULL ){
	count++;
      }

      fclose(fp_inp);
    }
    else{
      printf("error #1 in saving *.scfout\n"); 
    }

    /* write the input file */

    if ((fp_inp = fopen(inputfile,"r")) != NULL){

      setvbuf(fp_inp,buf,_IOFBF,fp_bsize);  /* setvbuf */
      i_vec[0] = count;
      fwrite(i_vec, sizeof(int), 1, fp);

      /* fgets gets a carriage return */
      while( fgets(strg, MAX_LINE_SIZE, fp_inp ) != NULL ){
	fwrite(strg, sizeof(char), MAX_LINE_SIZE, fp);
      }

      fclose(fp_inp);
    }
    else{
      printf("error #1 in saving *.scfout\n"); 
    }
  }

}
