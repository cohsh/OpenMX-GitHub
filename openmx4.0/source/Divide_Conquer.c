/**********************************************************************
  Divide_Conquer.c:

     Divide_Conquer.c is a subroutine to perform a divide and conquer
     method for eigenvalue problem

  Log of Divide_Conquer.c:

     10/Dec/2003  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "mpi.h"
#include "openmx_common.h"
#include "lapack_prototypes.h"
#include "dc_solver.h"
#include <omp.h>

/* Store each basis in its final BLAS layout for the lifetime of
   the neighbor list. Releasing it does not require that list. */
void Allocate_DC_Overlap(int report)
{
  if (Solver!=1 && Solver!=5) return;
  S12 = Force_Zeros((size_t)Matomnum+1,sizeof(*S12));
  size_t bytes = 0;
  for (int a=0; a<=Matomnum; a++){
    int n = a ? local_cluster_layout(a,NULL,NULL) : 0;
    size_t pitch = (size_t)n+1;
    S12[a] = dc_new_basis(n);
    bytes += pitch*pitch*sizeof(double);
  }
  if (report) PrintMemory("truncation: S12",bytes,NULL);
}

void Free_DC_Overlap(void)
{
  if (!S12) return;
  for (int a=0; a<=Matomnum; a++) dc_free_rows(S12[a],S12[a][0]);
  free(S12);
  S12 = NULL;
}

static int *dc_counts(int rank)
{
  int *sizes = Force_Zeros((size_t)Matomnum+1,sizeof(*sizes));
  FNAN[0] = 1;
  SNAN[0] = 0;
  sizes[0] = 1;
  for (int a=1; a<=Matomnum; a++){
    sizes[a] = local_cluster_layout(a,NULL,NULL);
    if (sizes[a]>(INT_MAX-2)/4) dc_error("cluster too large");
    if (level_stdout>=2)
      printf("<DC> myid=%i Mc_AN=%2d Gc_AN=%2d Msize=%3d\n",rank,a,M2G[a],sizes[a]);
  }
  return sizes;
}

static double **dc_levels(const int *sizes, int components, size_t *entries)
{
  double **levels = Force_Zeros((size_t)Matomnum+1,sizeof(*levels));
  for (int a=0; a<=Matomnum; a++){
    size_t n = a ? components*sizes[a] : 1;
    levels[a] = Force_Zeros(n,sizeof(double));
    *entries += n;
  }
  return levels;
}

static double dc_electrons(void)
{
  double local = 0.0, total;
  for (int a=1; a<=Matomnum; a++) local += Spe_Core_Charge[WhatSpecies[M2G[a]]];
  MPI_Allreduce(&local,&total,1,MPI_DOUBLE,MPI_SUM,mpi_comm_level1);
  return total;
}

static inline double dc_fermi(double energy, double limit)
{
  double x = (energy-ChemP)*Beta;
  if (x < -limit) x = -limit;
  if (x > limit) x = limit;
  return 1.0/(1.0+exp(x));
}

/* SCF accumulates a trace for every pole. A DOS row also resolves
   the diagonal and off-diagonal components for one selected state. */
typedef struct {
  double up, down, re, im;
} DcWeight;

static DcWeight dc_project_row(const DcPoles *p, int atom, double ***overlap,
                               int spin, int i, double *trace, int state)
{
  DcWeight v = {0.0};
  for (int h=0; h<=FNAN[atom]; h++){
    int cols = band_orbitals(natn[atom][h]);
    for (int j=0; j<cols; j++){
      double s = overlap[h][i][j];
      DcPair pair = dc_pair(p,h,i,j);
      if (SpinP_switch==3){
        if (trace){
          for (int k=0; k<p->states; k++){
            double spin_sum = dc_spin(p,pair,0,k).r+dc_spin(p,pair,1,k).r;
            trace[k] += spin_sum*s;
          }
        }
        else {
          dcomplex cross = dc_spin(p,pair,2,state);
          v.up += dc_spin(p,pair,0,state).r*s;
          v.down += dc_spin(p,pair,1,state).r*s;
          v.re += cross.r*s;
          /* Charge density uses the conjugate of the stored spin block. */
          v.im -= cross.i*s;
        }
      }
      else if (trace){
        for (int k=0; k<p->states; k++) trace[k] += dc_real(p,pair,spin,k)*s;
      }
      else v.up += dc_real(p,pair,spin,state)*s;
    }
  }
  return v;
}

static void dc_weights(DcPoles *poles, double ****overlap, double ***weights, int channels)
{
#pragma omp parallel for schedule(static,1)
  for (int a=1; a<=Matomnum; a++){
    double start, end;
    dtime(&start);
    int g = M2G[a];
    for (int ch=0; ch<channels; ch++)
      for (int i=0; i<poles[a].rows; i++)
        dc_project_row(poles+a,g,overlap[a],ch,i,weights[ch][a],0);
    dtime(&end);
    time_per_atom[g] += end-start;
  }
}

/* Keep the serial channel order for real matrices and the cyclic atom
   reduction for spinors. Only the active team contributes to the sum. */
static double dc_moment(const DcPoles *poles, double ***energies, double ***weights,
                        int first, int channels, double limit, int moment, double *partial)
{
  int threads = 1;
  double degeneracy = SpinP_switch==0 ? 2.0 : 1.0;
#pragma omp parallel if(SpinP_switch==3)
  {
    int id = omp_get_thread_num(), team = omp_get_num_threads();
    if (!id) threads = team;
    double local = 0;
    for (int ch=first; ch<first+channels; ch++){
      for (int a=1+id; a<=Matomnum; a+=team){
        for (int state=0; state<poles[a].states; state++){
          double e = energies[ch][a][state];
          double f = dc_fermi(e,limit);
          local += (moment ? f*e : degeneracy*f)*weights[ch][a][state];
        }
      }
    }
    partial[id] = local;
  }
  double result = 0;
  for (int i=0; i<threads; i++) result += partial[i];
  return result;
}

static void dc_occupations(const DcPoles *poles, double ***energies, double ***weights,
                           int channels, double limit, int myid, double *eigen_energy)
{
  double total = dc_electrons();
  double right = SpinP_switch==3 ? 25.0 : 30.0, left = -right;
  double *partial = Force_Zeros(omp_get_max_threads(),sizeof(*partial));
  for (int iter=0; iter<1000; iter++){
    ChemP = 0.5*(left+right);
    double count;
    double local = dc_moment(poles,energies,weights,0,channels,limit,0,partial);
    MPI_Allreduce(&local,&count,1,MPI_DOUBLE,MPI_SUM,mpi_comm_level1);
    double error = (total-count)-system_charge;
    if (myid==Host_ID && level_stdout>=2)
      printf("ChemP=%*.12f TZ=%*.12f Num_state=%*.12f\n",
             DC_ENERGY_WIDTH,ChemP,DC_ENERGY_WIDTH,total,DC_ENERGY_WIDTH,count);
    if (!isfinite(error)) dc_error("nonfinite electron count");
    if (fabs(error)<1.0e-11) break;
    if (iter==999 || ChemP==left || ChemP==right)
      dc_error("electron count did not converge in the retained subspace");
    if (error>=0.0) left = ChemP;
    else right = ChemP;
  }

  double local[2] = {0.0,0.0};
  for (int ch=0; ch<channels; ch++)
    local[ch] = dc_moment(poles,energies,weights,ch,1,limit,1,partial);
  free(partial);
  MPI_Allreduce(local,eigen_energy,2,MPI_DOUBLE,MPI_SUM,mpi_comm_level1);
  if (SpinP_switch==0) eigen_energy[1] = eigen_energy[0];
}

/* Walk contiguous poles in ascending energy order. Reuse the projected
   weight array for occupations once the chemical potential is fixed. */
static void dc_density(const DcPoles *poles, double ***energies, double ***weights,
                       double limit, SpinBlocks density, SpinBlocks weighted)
{
  int nc = SpinP_switch==3;
  int extra = nc && dc_imaginary();
#pragma omp parallel for schedule(static,1)
  for (int a=1; a<=Matomnum; a++){
    double start, end;
    dtime(&start);
    int g = M2G[a];
    const DcPoles *p = poles+a;
    for (int ch=0; ch<=(nc ? 0 : SpinP_switch); ch++){
      const double *e = energies[ch][a];
      double *f = weights[ch][a];
      for (int k=0; k<p->states; k++) f[k] = dc_fermi(e[k],limit);
      for (int h=0; h<=FNAN[g]; h++){
        int cols = band_orbitals(natn[g][h]);
        for (int i=0; i<p->rows; i++){
          for (int j=0; j<cols; j++){
            DcPair pair = dc_pair(p,h,i,j);
            for (int field=ch; field<=(nc ? 2 : ch); field++){
              double sum = 0, energy = 0, imaginary = 0, cross_energy = 0;
              for (int k=0; k<p->states; k++){
                dcomplex v = nc ? dc_spin(p,pair,field,k)
                                : (dcomplex){dc_real(p,pair,field,k),0.0};
                double term = f[k]*v.r;
                sum += term;
                energy += term*e[k];
                if (extra || field==2){
                  double imag_term = f[k]*v.i;
                  imaginary += imag_term;
                  if (field==2) cross_energy += imag_term*e[k];
                }
              }
              density[field][a][h][i][j] = sum;
              weighted[field][a][h][i][j] = energy;
              if (field==2){
                density[3][a][h][i][j] = imaginary;
                weighted[3][a][h][i][j] = cross_energy;
              }
              else if (extra) iDM[0][field][a][h][i][j] = imaginary;
            }
          }
        }
      }
    }
    dtime(&end);
    time_per_atom[g] += end-start;
  }
}

static void dc_bond_energy(SpinBlocks density, SpinBlocks hks, SpinBlocks imag, double *total)
{
  double local[2] = {0.0,0.0};
  int extra = SpinP_switch==3 && dc_imaginary();
  for (int a=1; a<=Matomnum; a++){
    int g = M2G[a];
    for (int h=0; h<=FNAN[g]; h++){
      int cols = band_orbitals(natn[g][h]);
      for (int i=0; i<band_orbitals(g); i++){
        for (int j=0; j<cols; j++){
          if (SpinP_switch!=3){
            for (int ch=0; ch<=SpinP_switch; ch++)
              local[ch] += density[ch][a][h][i][j]*hks[ch][a][h][i][j];
          }
          else {
            double term = density[0][a][h][i][j]*hks[0][a][h][i][j];
            if (extra) term -= iDM[0][0][a][h][i][j]*imag[0][a][h][i][j];
            term += density[1][a][h][i][j]*hks[1][a][h][i][j];
            if (extra) term -= iDM[0][1][a][h][i][j]*imag[1][a][h][i][j];
            term += 2.0*density[2][a][h][i][j]*hks[2][a][h][i][j];
            double cross = hks[3][a][h][i][j];
            if (extra) cross += imag[2][a][h][i][j];
            local[0] += term-2.0*density[3][a][h][i][j]*cross;
          }
        }
      }
    }
  }
  MPI_Allreduce(local,total,2,MPI_DOUBLE,MPI_SUM,mpi_comm_level1);
  if (SpinP_switch==0) total[1] = total[0];
}

/* The DOS paths use the same local eigensystems as SCF. Only the host
   writes the common descriptor. Each rank owns one vector file. */
static void dc_dos(DcSpectrum spectrum, double ****OLP0, int myid)
{
  enum { level_width = 10 };
  int i;
  DcPoles *Residues = spectrum.poles;
  int nc = spectrum.spinor!=NULL;
  char path[YOUSO10];
  int length = snprintf(path,sizeof(path),"%s%s.Dos.vec%d",filepath,filename,myid);
  if (length<0 || (size_t)length>=sizeof(path)) dc_error("DOS path too long");
  FILE *fp_ev = fopen(path,"w");
  if (!fp_ev) dc_error("cannot open the local DOS file");
  for (int spin=0; spin<=(nc ? 0 : SpinP_switch); spin++){
    for (int a=1; a<=Matomnum; a++){
      double start, end;
      dtime(&start);
      const DcPoles *p = Residues+a;
      int atom = M2G[a];
      double *energy = nc ? spectrum.spinor[a] : spectrum.collinear[spin][a];
      double theta = nc ? Angle0_Spin[atom] : 0.0, phi = nc ? Angle1_Spin[atom] : 0.0;
      if (nc) fprintf(fp_ev,"<AN%d\n%d %d\n",atom,p->states,p->states);
      else fprintf(fp_ev,"<AN%dAN%d\n%d\n",atom,spin,p->states);
      for (int k=0; k<p->states; k++){
        fprintf(fp_ev,"%4d  %*.6f ",k,level_width,energy[k]);
        if (nc) fprintf(fp_ev,"%*.6f ",level_width,energy[k]);
        else fputc(' ',fp_ev);
        for (int row=0; row<p->rows; row++){
          DcWeight v = dc_project_row(p,atom,OLP0[a],spin,row,NULL,k);
          if (nc){
            double mean = 0.5*(v.up+v.down), axial = 0.5*cos(theta)*(v.up-v.down);
            double transverse = (v.re*cos(phi)-v.im*sin(phi))*sin(theta);
            fprintf(fp_ev,"%8.5f %8.5f ",mean+axial+transverse,mean-axial-transverse);
          }
          else fprintf(fp_ev,"%8.5f",v.up);
        }
        fputc('\n',fp_ev);
      }
      if (nc) fprintf(fp_ev,"AN%d>\n",atom);
      else fprintf(fp_ev,"AN%dAN%d>\n",atom,spin);
      dtime(&end);
      time_per_atom[atom] += end-start;
    }
  }
  if (fclose(fp_ev)) dc_error("cannot write the local DOS file");
  if (myid!=Host_ID) return;
  length = snprintf(path,sizeof(path),"%s%s.Dos.val",filepath,filename);
  if (length<0 || (size_t)length>=sizeof(path)) dc_error("DOS path too long");
  FILE *fp_eig = fopen(path,"w");
  if (!fp_eig) dc_error("cannot open the DOS descriptor");
  fprintf(fp_eig,"mode        5\n");
  fprintf(fp_eig,"NonCol      %d\n",nc);
  fprintf(fp_eig,"Nspin       %d\n",nc ? 1 : SpinP_switch);
  fprintf(fp_eig,"Erange      %lf %lf\n",Dos_Erange[0],Dos_Erange[1]);
  fprintf(fp_eig,"atomnum     %d\n",atomnum);
  fprintf(fp_eig,"<WhatSpecies\n");
  for (i=1;i<=atomnum;i++) {
    fprintf(fp_eig,"%d ",WhatSpecies[i]);
  }
  fprintf(fp_eig,"\nWhatSpecies>\n");
  fprintf(fp_eig,"SpeciesNum     %d\n",SpeciesNum);
  fprintf(fp_eig,"<Spe_Total_CNO\n");
  for (i=0;i<SpeciesNum;i++) {
    fprintf(fp_eig,"%d ",Spe_Total_CNO[i]);
  }
  fprintf(fp_eig,"\nSpe_Total_CNO>\n");
  fprintf(fp_eig,"MaxL           %d\n",Supported_MaxL);
  fprintf(fp_eig,"<Spe_Num_CBasis\n");
  for (i=0;i<SpeciesNum;i++) {
    for (int l=0; l<=Supported_MaxL; l++) fprintf(fp_eig,"%d ",Spe_Num_CBasis[i][l]);
    fprintf(fp_eig,"\n");
  }
  fprintf(fp_eig,"Spe_Num_CBasis>\n");
  fprintf(fp_eig,"ChemP       %lf\n",ChemP);
  if (nc){
    fprintf(fp_eig,"<SpinAngle\n");
    for (i=1; i<=atomnum; i++) {
      fprintf(fp_eig,"%lf %lf\n",Angle0_Spin[i],Angle1_Spin[i]);
    }
    fprintf(fp_eig,"SpinAngle>\n");
  }
  if (fclose(fp_eig)) dc_error("cannot write the DOS descriptor");
}

double Divide_Conquer(char *mode, int SCF_iter, SpinBlocks Hks, SpinBlocks ImNL, double ****OLP0,
                      SpinBlocks CDM, SpinBlocks EDM, double Eele0[2], double Eele1[2])
{
  static int firsttime = 1;
  int myid;
  MPI_Comm_rank(mpi_comm_level1,&myid);
  double TStime;
  dtime(&TStime);
  int spinor = SpinP_switch==3;
  if (!spinor && ((SpinP_switch!=0 && SpinP_switch!=1) || SO_switch))
    dc_error("unsupported spin configuration");

  double timer = OpenMX_StartTimer(0);
  Exchange_Atom_Matrix(Hks,SpinP_switch+1,Spe_Total_CNO,SecondShell);
  if (spinor && dc_imaginary())
    Exchange_Atom_Matrix(ImNL,List_YOUSO[5],Spe_Total_CNO,SecondShell);
  if (SCF_iter<=2) Exchange_Atom_Matrix(&OLP0,1,Spe_Total_CNO,SecondShell);

  OpenMX_StopTimer(PROFILE_DC_EXCHANGE,timer,0);

  int channels = spinor ? 1 : SpinP_switch+1;
  int *Msize = dc_counts(myid);
  DcPoles *Residues = Force_Zeros((size_t)Matomnum+1,sizeof(*Residues));
  double **energies[2], **weights[2];
  size_t entries = 0;
  for (int ch=0; ch<channels; ch++) energies[ch] = dc_levels(Msize,spinor+1,&entries);
  if (firsttime) PrintMemory("Divide_Conquer: EVal",sizeof(double)*entries,NULL);

  DcSpectrum spectrum = {.count=Msize, .poles=Residues};
  if (spinor) spectrum.spinor = energies[0];
  else spectrum.collinear = energies;
  timer = OpenMX_StartTimer(0);
  dc_clusters(Hks,ImNL,OLP0,SCF_iter ? S12 : NULL,SCF_iter<=2,spectrum);
  OpenMX_StopTimer(PROFILE_DC_CLUSTERS,timer,0);

  int scf = strcasecmp(mode,"scf")==0;
  if (scf){
    double limit = spinor ? 50.0 : 30.0;
    timer = OpenMX_StartTimer(0);
    entries = 0;
    for (int ch=0; ch<channels; ch++) weights[ch] = dc_levels(Msize,spinor+1,&entries);
    if (firsttime) PrintMemory("Divide_Conquer: PDOS_DC",sizeof(double)*entries,NULL);
    dc_weights(Residues,OLP0,weights,channels);
    OpenMX_StopTimer(PROFILE_DC_WEIGHTS,timer,0);

    timer = OpenMX_StartTimer(0);
    dc_occupations(Residues,energies,weights,channels,limit,myid,Eele0);
    OpenMX_StopTimer(PROFILE_DC_OCCUPATIONS,timer,0);

    timer = OpenMX_StartTimer(0);
    dc_density(Residues,energies,weights,limit,CDM,EDM);
    dc_bond_energy(CDM,Hks,ImNL,Eele1);
    OpenMX_StopTimer(PROFILE_DC_DENSITY,timer,0);
    if (level_stdout>=3 && myid==Host_ID){
      for (int term=0; term<2; term++){
        const double *values = term ? Eele1 : Eele0;
        printf("Eele%d0=%*.12f Eele%d1=%*.12f\n",term,DC_ENERGY_WIDTH,values[0],
               term,DC_ENERGY_WIDTH,values[1]);
      }
    }
  }
  else if (strcasecmp(mode,"dos")==0){
    timer = OpenMX_StartTimer(0);
    dc_dos(spectrum,OLP0,myid);
    OpenMX_StopTimer(PROFILE_DC_DOS,timer,0);
  }

  for (int ch=0; ch<channels; ch++){
    for (int a=0; a<=Matomnum; a++){
      free(energies[ch][a]);
      if (scf) free(weights[ch][a]);
    }
    free(energies[ch]);
    if (scf) free(weights[ch]);
  }
  dc_free_poles(Residues,firsttime);
  free(Msize);
  firsttime = 0;
  double end;
  dtime(&end);
  return end-TStime;
}
