/**********************************************************************
  Make_InputFile_with_FinalCoord.c:

     Make_InputFile_with_FinalCoord.c is a subrutine to make an input file
     with the final coordinate of the system.

  Log of Make_InputFile_with_FinalCoord.c:

     19/Sep./2007  Released by T. Ozaki

***********************************************************************/
 
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <ctype.h>
#include <string.h>

/*  stat section */
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
/*  end stat section */
#include "openmx_common.h"
#include "md_velocity.h"
#include "tran_variables.h"
#include "mpi.h"


static FILE *open_restart_input(const char *file)
{
  char path[2*YOUSO10+2];
  int length = snprintf(path, sizeof(path), "%s%s#", filepath, file);
  if (length<0 || (size_t)length>=sizeof(path)){
    fprintf(stderr, "Restart file name too long.\n");
    return NULL;
  }
  FILE *fp = fopen(path, "w");
  if (!fp) perror(path);
  return fp;
}

static void write_velocity_block(FILE *fp, int previous)
{
  const char *key = previous ? "MD.Init.Velocity.Prev" : "MD.Init.Velocity";
  fprintf(fp, "<%s\n", key);
  for (int i=1; i<=atomnum; i++){
    double v[3];
    MD_VelocityInMeters(Gxyz[i], previous, v);
    fprintf(fp, " %4d    %20.14f  %20.14f  %20.14f\n", i, v[0], v[1], v[2]);
  }
  fprintf(fp, "%s>\n", key);
}

/* Regenerate these fields once for each restart format. */
static int replace_restart_field(FILE *fp, const char *line)
{
  char row[800];
  if (strncmp(line,"scf.restart",11)==0 || strncmp(line,"scf.fixed.grid",14)==0) return 1;
  if (!MD_HasVelocity(MD_switch) || strncmp(line, "<md.init.velocity", 17)!=0) return 0;
  for (int i=0; i<=atomnum; i++){
    if (!fgets(row, sizeof(row), fp)) break;
  }
  return 1;
}

static void append_restart_fields(FILE *fp)
{
  fprintf(fp,"\nscf.restart    on\nscf.fixed.grid   %.14f  %.14f  %.14f\n",
            Grid_Origin[1],Grid_Origin[2],Grid_Origin[3]);
  if (!MD_HasVelocity(MD_switch)) return;
  fputc('\n', fp);
  write_velocity_block(fp, 0);
  if (Solver==4) return;

  int thermostat = MD_switch==9 || MD_switch==29 || MD_switch==30;
  if (thermostat || MD_switch==1 || MD_switch==15){
    fputc('\n', fp);
    write_velocity_block(fp, 1);
  }
  if (thermostat){
    fprintf(fp,"\nNH.R      %20.15f\n",NH_R);
    fprintf(fp,"NH.nzeta  %20.15f\n",NH_nzeta);
    fprintf(fp,"NH.czeta  %20.15f\n",NH_czeta);
  }
}

static void write_structure(FILE *fp1, FILE *fp2, int MD_iter)
{
  int i,j,Gc_AN,c,n1,k;
  int geoopt_restart_flag;
  int MD_Current_Iter_flag;
  int Atoms_UnitVectors_flag;
  int Atoms_UnitVectors_Velocity_flag;
  int Atoms_UnitVectors_Unit_flag;
  int NPT_WV_F0_flag;
  double c1,c2,c3;
  double tmpxyz[4];
  char st[800];
  char st1[800];
  char *tp;

    /* initialize */

    geoopt_restart_flag = 0;
    MD_Current_Iter_flag = 0;
    Atoms_UnitVectors_flag = 0;
    Atoms_UnitVectors_Unit_flag = 0;
    Atoms_UnitVectors_Velocity_flag = 0;
    NPT_WV_F0_flag = 0;

    /* recalculate rtv */    

    double CellV,tmp[4];

    Cross_Product(tv[2],tv[3],tmp);
    CellV = Dot_Product(tv[1],tmp); 
    Cell_Volume = fabs(CellV);

    Cross_Product(tv[2],tv[3],tmp);
    rtv[1][1] = 2.0*PI*tmp[1]/CellV;
    rtv[1][2] = 2.0*PI*tmp[2]/CellV;
    rtv[1][3] = 2.0*PI*tmp[3]/CellV;
  
    Cross_Product(tv[3],tv[1],tmp);
    rtv[2][1] = 2.0*PI*tmp[1]/CellV;
    rtv[2][2] = 2.0*PI*tmp[2]/CellV;
    rtv[2][3] = 2.0*PI*tmp[3]/CellV;
  
    Cross_Product(tv[1],tv[2],tmp);
    rtv[3][1] = 2.0*PI*tmp[1]/CellV;
    rtv[3][2] = 2.0*PI*tmp[2]/CellV;
    rtv[3][3] = 2.0*PI*tmp[3]/CellV;
 
      while (fgets(st,800,fp2)!=NULL){

        string_tolower(st,st1); 

        /* find the specification of <atoms.speciesandcoordinates */

        if (strncmp(st1,"<atoms.speciesandcoordinates",28)==0){

          fprintf(fp1,"%s",st);

          /* replace the atomic coordinates */

          for (i=1; i<=atomnum; i++){

            fgets(st,800,fp2);
            string_tolower(st,st1);

            /* serial number */
	    tp = strtok(st, " ");
	    if (tp!=NULL) fprintf(fp1,"%4s",tp);

            /* name of species */
            tp =strtok(NULL, " ");  
	    if (tp!=NULL) fprintf(fp1," %4s",tp);

            /* "Ang" */ 
            if (coordinates_unit==0){

	      /* x-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i][1]*BohrR);

	      /* y-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i][2]*BohrR);

	      /* z-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i][3]*BohrR);
            }

            /* AU */
            else if (coordinates_unit==1){

	      /* x-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i][1]);

	      /* y-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i][2]);

	      /* z-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i][3]);
            }

            /* FRAC */
            else if (coordinates_unit==2){

              /* The zero is taken as the origin of the unit cell. */

              tmpxyz[1] = Gxyz[i][1] - Grid_Origin[1];
              tmpxyz[2] = Gxyz[i][2] - Grid_Origin[2];
              tmpxyz[3] = Gxyz[i][3] - Grid_Origin[3];

   	      c1 = Dot_Product(tmpxyz,rtv[1])*0.5/PI;
              c2 = Dot_Product(tmpxyz,rtv[2])*0.5/PI;
              c3 = Dot_Product(tmpxyz,rtv[3])*0.5/PI;

	      /* a-axis */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",c1);

	      /* b-axis */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",c2);

	      /* c-axis */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",c3);
            }

	    while (tp!=NULL){
	      tp =strtok(NULL, " ");  
	      if (tp!=NULL) fprintf(fp1,"     %s",tp);
	    }

          } 

        }


        /* geoopt.restart */

        else if (strncmp(st1,"geoopt.restart",11)==0){
          fprintf(fp1,"geoopt.restart    on\n");
          geoopt_restart_flag = 1;
	}

        else if (replace_restart_field(fp2, st1)) continue;

        /* NH.R, NH.nzeta, and NH.czeta */

        else if (strncmp(st1,"nh.r",4)==0){
          /* nothing is done .*/
	}

        else if (strncmp(st1,"nh.nzeta",8)==0){
          /* nothing is done .*/
	}

        else if (strncmp(st1,"nh.czeta",8)==0){
          /* nothing is done .*/
	}

        /* MD.Current.Iter */

        else if (strncmp(st1,"md.current.iter",15)==0){

          fprintf(fp1,"MD.Current.Iter  %2d\n",MD_iter);

          MD_Current_Iter_flag = 1;
	}

        /* Atoms.UnitVectors */

        else if (Atoms_UnitVectors_flag==0 && strncmp(st1,"<atoms.unitvectors",18)==0){

          for (i=1; i<=4; i++){
            fgets(st,800,fp2);
	  }

          fprintf(fp1,"<Atoms.UnitVectors\n");

	  for (i=1; i<=3; i++){
	    for (j=1; j<=3; j++){

	      if (unitvector_unit==0){ /* Ang */
		fprintf(fp1," %18.15f ",tv[i][j]*BohrR);
	      }
	      else{                    /* AU */  
		fprintf(fp1," %18.15f ",tv[i][j]);
	      }
	    }
	    fprintf(fp1,"\n");
	  }

          fprintf(fp1,"Atoms.UnitVectors>\n");

          Atoms_UnitVectors_flag = 1;
	}

        /* Atoms.UnitVectors.Unit */

        else if (strncmp(st1,"atoms.unitvectors.unit",22)==0){

          if      (unitvector_unit==0)  fprintf(fp1,"Atoms.UnitVectors.Unit  Ang\n");
          else if (unitvector_unit==1)  fprintf(fp1,"Atoms.UnitVectors.Unit  AU\n");

          Atoms_UnitVectors_Unit_flag = 1;
	}

        else if ( strncmp(st1,"<atoms.unitvectors.velocity",27)==0
                 && ( MD_switch==27  ||  // NPT_VS_PR
                      MD_switch==28  ||  // NPT_VS_WV
                      MD_switch==29  ||  // NPT_NH_PR
                      MD_switch==30      // NPT_NH_WV
	      )){

          /* velocity of lattice vectors at this moment */ 

          fprintf(fp1,"<Atoms.Unitvectors.Velocity\n");

	  for (i=1; i<=3; i++){
	    for (j=1; j<=3; j++){
              fprintf(fp1," %25.22f ",tv_velocity[i][j]); 
   	    } 
	    fprintf(fp1,"\n");
	  } 

          fprintf(fp1,"Atoms.Unitvectors.Velocity>\n");

          Atoms_UnitVectors_Velocity_flag = 1;

	} /* <atoms.unitvectors.velocity */

        else if ( strncmp(st1,"<NPT.WV.F0",10)==0
                 && ( MD_switch==27  ||  // NPT_VS_PR
                      MD_switch==28  ||  // NPT_VS_WV
                      MD_switch==29  ||  // NPT_NH_PR
                      MD_switch==30      // NPT_NH_WV
	      )){

          fprintf(fp1,"<NPT.WV.F0\n");

	  for (i=1; i<=3; i++){
	    for (j=1; j<=3; j++){
              fprintf(fp1," %25.22f ",NPT_WV_F0[i][j]); 
   	    } 
	    fprintf(fp1,"\n");
	  } 

          fprintf(fp1,"NPT.WV.F0>\n");

          NPT_WV_F0_flag = 1;
	}

        else{
          fprintf(fp1,"%s",st);
	}
      }

    /* add the restart flag for geometry optimization if it was not found. */

    if (geoopt_restart_flag==0 &&
       (MD_switch==3 || MD_switch==4 || MD_switch==5 || MD_switch==6 || MD_switch==7) ){
      fprintf(fp1,"\ngeoopt.restart    on\n");
    }


    /* add MD.Current.Iter if it was not found. */

    if (MD_Current_Iter_flag==0){

      fprintf(fp1,"\nMD.Current.Iter  %2d\n",MD_iter);
    }

    /* add Atoms.UnitVectors if it was not found. */

    if (Atoms_UnitVectors_flag==0){

      fprintf(fp1,"\n");
      fprintf(fp1,"<Atoms.UnitVectors\n");

      for (i=1; i<=3; i++){
	for (j=1; j<=3; j++){

          if (unitvector_unit==0){ /* Ang */
  	    fprintf(fp1," %18.15f ",tv[i][j]*BohrR);
	  }
          else{                    /* AU */  
  	    fprintf(fp1," %18.15f ",tv[i][j]);
	  }

	}
	fprintf(fp1,"\n");
      }

      fprintf(fp1,"Atoms.UnitVectors>\n");
    }

    /* add Atoms.UnitVectors.Unit if it was not found. */

    if (Atoms_UnitVectors_Unit_flag==0){

      fprintf(fp1,"\n");

      if (unitvector_unit==0){ /* Ang */
        fprintf(fp1,"Atoms.UnitVectors.Unit  Ang\n");
      }
      else{
        fprintf(fp1,"Atoms.UnitVectors.Unit  AU\n");
      }
    }

    /* add Atoms.UnitVectors.Velocity if it was not found. */

    if ( Atoms_UnitVectors_Velocity_flag==0
	 && ( MD_switch==27  ||  // NPT_VS_PR
	      MD_switch==28  ||  // NPT_VS_WV
	      MD_switch==29  ||  // NPT_NH_PR
	      MD_switch==30      // NPT_NH_WV
      )){

      fprintf(fp1,"\n");

      /* velocity of lattice vectors at this moment */ 

      fprintf(fp1,"<Atoms.Unitvectors.Velocity\n");

      for (i=1; i<=3; i++){
	for (j=1; j<=3; j++){
	  fprintf(fp1," %25.22f ",tv_velocity[i][j]); 
	} 
	fprintf(fp1,"\n");
      } 

      fprintf(fp1,"Atoms.Unitvectors.Velocity>\n");

    }

    /* add NPT.WV.F0 if it was not found. */

    if (NPT_WV_F0_flag==0
	&& ( MD_switch==27  ||  // NPT_VS_PR
	     MD_switch==28  ||  // NPT_VS_WV
	     MD_switch==29  ||  // NPT_NH_PR
	     MD_switch==30      // NPT_NH_WV
      )){

      fprintf(fp1,"\n");
      fprintf(fp1,"<NPT.WV.F0\n");

      for (i=1; i<=3; i++){
	for (j=1; j<=3; j++){
	  fprintf(fp1," %25.22f ",NPT_WV_F0[i][j]); 
	} 
	fprintf(fp1,"\n");
      } 

      fprintf(fp1,"NPT.WV.F0>\n");
    }
}

static void write_device(FILE *fp1, FILE *fp2)
{
  int i,Gc_AN,c,n1,k;
  double c1,c2,c3;
  char st[800];
  char st1[800];
  char *tp;

      while (fgets(st,800,fp2)!=NULL){

        string_tolower(st,st1); 

        /* find the specification of <leftleadatoms.speciesandcoordinates */

        if (strncmp(st1,"<leftleadatoms.speciesandcoordinates",35)==0){

          fprintf(fp1,"%s",st);

          /* replace the atomic coordinates */

          for (i=1; i<=Latomnum; i++){

            fgets(st,800,fp2);
            string_tolower(st,st1);

            /* serial number */
	    tp = strtok(st, " ");
	    if (tp!=NULL) fprintf(fp1,"%4s",tp);

            /* name of species */
            tp =strtok(NULL, " ");  
	    if (tp!=NULL) fprintf(fp1," %4s",tp);

            /* "Ang" */ 
            if (coordinates_unit==0){

	      /* x-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i][1]*BohrR);

	      /* y-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i][2]*BohrR);

	      /* z-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i][3]*BohrR);
            }

            /* AU */
            else if (coordinates_unit==1){

	      /* x-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i][1]);

	      /* y-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i][2]);

	      /* z-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i][3]);
            }

	    while (tp!=NULL){
	      tp =strtok(NULL, " ");  
	      if (tp!=NULL) fprintf(fp1,"     %s",tp);
	    }

          } 
	}

        /* find the specification of <atoms.speciesandcoordinates */

        else if (strncmp(st1,"<atoms.speciesandcoordinates",28)==0){

          fprintf(fp1,"%s",st);

          /* replace the atomic coordinates */

          for (i=1; i<=Catomnum; i++){

            fgets(st,800,fp2);
            string_tolower(st,st1);

            /* serial number */
	    tp = strtok(st, " ");
	    if (tp!=NULL) fprintf(fp1,"%4s",tp);

            /* name of species */
            tp =strtok(NULL, " ");  
	    if (tp!=NULL) fprintf(fp1," %4s",tp);

            /* "Ang" */ 
            if (coordinates_unit==0){

	      /* x-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i+Latomnum][1]*BohrR);

	      /* y-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i+Latomnum][2]*BohrR);

	      /* z-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i+Latomnum][3]*BohrR);
            }

            /* AU */
            else if (coordinates_unit==1){

	      /* x-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i+Latomnum][1]);

	      /* y-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i+Latomnum][2]);

	      /* z-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i+Latomnum][3]);
            }

	    while (tp!=NULL){
	      tp =strtok(NULL, " ");  
	      if (tp!=NULL) fprintf(fp1,"     %s",tp);
	    }
          }
        }

        /* find the specification of <rightleadatoms.speciesandcoordinates */

        else if (strncmp(st1,"<rightleadatoms.speciesandcoordinates",36)==0){

          fprintf(fp1,"%s",st);

          /* replace the atomic coordinates */

          for (i=1; i<=Ratomnum; i++){

            fgets(st,800,fp2);
            string_tolower(st,st1);

            /* serial number */
	    tp = strtok(st, " ");
	    if (tp!=NULL) fprintf(fp1,"%4s",tp);

            /* name of species */
            tp =strtok(NULL, " ");  
	    if (tp!=NULL) fprintf(fp1," %4s",tp);

            /* "Ang" */ 
            if (coordinates_unit==0){

	      /* x-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i+Latomnum+Catomnum][1]*BohrR);

	      /* y-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i+Latomnum+Catomnum][2]*BohrR);

	      /* z-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i+Latomnum+Catomnum][3]*BohrR);
            }

            /* AU */
            else if (coordinates_unit==1){

	      /* x-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i+Latomnum+Catomnum][1]);

	      /* y-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i+Latomnum+Catomnum][2]);

	      /* z-coordinate */
	      tp =strtok(NULL, " ");  
	      fprintf(fp1,"  %18.14f",Gxyz[i+Latomnum+Catomnum][3]);
            }

	    while (tp!=NULL){
	      tp =strtok(NULL, " ");  
	      if (tp!=NULL) fprintf(fp1,"     %s",tp);
	    }

          } 

        }


        else if (replace_restart_field(fp2, st1)) continue;

        else{
          fprintf(fp1,"%s",st);
	}
      }
}

void Make_InputFile_with_FinalCoord(char *file, int MD_iter)
{
  int rank;
  MPI_Comm_rank(mpi_comm_level1, &rank);
  if (rank!=Host_ID) return;

  FILE *input = fopen(file, "r");
  if (!input){
    perror(file);
    return;
  }
  FILE *output = open_restart_input(file);
  if (output){
    if (Solver==4) write_device(output, input);
    else write_structure(output, input, MD_iter);
    append_restart_fields(output);
    int failed = ferror(input) || ferror(output);
    if (fclose(output) || failed) fprintf(stderr, "Error writing the restart input.\n");
  }
  fclose(input);
}
