/**********************************************************************
  iterout.c:

     iterout.c is a subroutine to output xyz-coordinates
     at each MD step to filename.md and filename.md2.

  Log of iterout.c:

     22/Nov/2001  Released by T.Ozaki
     14/May/2004  Modified by M.Ohfuti
     22/Nov/2011  Modified by T.Ohwaki

***********************************************************************/

#include <stdio.h>
#include "openmx_common.h"
#include "md_velocity.h"

void iterout(int iter,double drctime,char filepath[YOUSO10],char filename[YOUSO10])
{
  int i,j,k,kk,myid;
  const int has_velocity = MD_HasVelocity(MD_switch);
  double angle0,angle1;
  char fileXYZ[YOUSO10+2];
  char fileSDRC[YOUSO10] = ".md";
  FILE *fp;
  char buf[fp_bsize];          /* setvbuf */

  fnjoint(filepath,filename,fileSDRC);

  if(MD_switch==1 || MD_switch==2 || MD_switch==9 || MD_switch==11 || MD_switch==15){
    Calc_Temp_Atoms(iter);
  }

  MPI_Comm_rank(mpi_comm_level1,&myid);
  if (myid!=Host_ID) return;

  /****************************************************
     cartesian coordinates for MD or geometry opt.
  ****************************************************/

  if ((fp = fopen(fileSDRC,"a")) != NULL){
    setvbuf(fp,buf,_IOFBF,fp_bsize);
    fprintf(fp,"%i \n",atomnum);
    if (MD_switch==14){
      fprintf(fp,"time= %8.3f (fs) Energy= %8.5f (Hartree) ",drctime,Utot);
      for (kk=1; kk<=num_AtGr; kk++)
        fprintf(fp,"Temperature[%d]= %8.3f ",kk,Temp_AtGr[kk]);
    }
    else if (has_velocity){
      fprintf(fp,"time= %8.3f (fs) Energy= %8.5f (Hartree) Temperature= %8.3f (Given Temp.= %8.3f) ",
              drctime,Utot,Temp,GivenTemp);
    }
    else fprintf(fp,"   time= %8.3f (fs)  Energy= %8.5f (Hartree) ",drctime,Utot);

    fprintf(fp,"Cell_Vectors= ");
    for (i=1; i<=3; i++){
      for (j=1; j<=3; j++) fprintf(fp,"%8.5f ",tv[i][j]*BohrR);
    }
    fprintf(fp," scf_conv=%d\n",scf_convergence_flag);

    for (k=1; k<=atomnum; k++){
      double velocity[3] = {0.0};
      if (has_velocity) MD_VelocityInMeters(Gxyz[k], 0, velocity);
      i = WhatSpecies[k];
      j = Spe_WhatAtom[i];
      angle0 = SpinP_switch==3 ? Angle0_Spin[k]/PI*180.0 : 0.0;
      angle1 = SpinP_switch==3 ? Angle1_Spin[k]/PI*180.0 : 0.0;

      /* Position in Angstrom, force in Ha/Bohr and velocity in m/s,
         followed by net charge, spin moment and polar angles. */
      fprintf(fp,"%4s   %8.5f %8.5f %8.5f  %8.5f %8.5f %8.5f %8.5f %8.5f %8.5f  %8.5f %8.5f %8.5f %8.5f\n",
              Atom_Symbol[j], Gxyz[k][1]*BohrR,Gxyz[k][2]*BohrR,Gxyz[k][3]*BohrR,
              -Gxyz[k][17],-Gxyz[k][18],-Gxyz[k][19],
              velocity[0],velocity[1],velocity[2],
              Spe_Core_Charge[i]-(InitN_USpin[k]+InitN_DSpin[k]),
              InitN_USpin[k]-InitN_DSpin[k], angle0,angle1);
    }
    fclose(fp);
  }
  else perror(fileSDRC);

  /****************************************************
      cartesian coordinates of the last structure
  ****************************************************/

  sprintf(fileXYZ,"%s2",fileSDRC);
  if ((fp = fopen(fileXYZ,"w")) != NULL){

    setvbuf(fp,buf,_IOFBF,fp_bsize);  /* setvbuf */
    fprintf(fp,"%i \n",atomnum);

    if (MD_switch==2 || MD_switch==11 || MD_switch==14 || MD_switch==15) {
      fprintf(fp,"time= %8.3f (fs) Energy= %8.5f (Hartree) Temperature= %8.3f\n",drctime,Utot,Temp);
    }
    else {
      fprintf(fp,"   time= %8.3f (fs)  Energy= %8.5f (Hartree)\n",drctime,Utot);
    } 

    for (k=1; k<=atomnum; k++){

      i = WhatSpecies[k];

      fprintf(fp,"%6d   %4s  %12.7f  %12.7f  %12.7f   %8.5f  %8.5f\n",
                k,
                SpeName[i],
                Gxyz[k][1]*BohrR,Gxyz[k][2]*BohrR,Gxyz[k][3]*BohrR,
                0.5*Spe_Core_Charge[i],0.5*Spe_Core_Charge[i]);                      
    }
    fclose(fp);
  }
  else perror(fileXYZ);

}
