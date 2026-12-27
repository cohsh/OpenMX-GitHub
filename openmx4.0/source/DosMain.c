/*
  DosMain system.Dos.val system.Dos.vec

  Generate total, atom and orbital spectra on a common energy grid.
  The integrated columns follow the original work by Sawada.
*/

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Inputtools.h"
#include "dos_integral.h"

#define eV2Hartree 27.2113845
#define PI 3.1415926535897932384626
#define YOUSO10 500

double ***EigenE;
double ****PDOS;
int **Msize1;


void *malloc_multidimarray(char *type, int N, int *size);
void OrderE0(double *e, int n);
void OrderE(double *e,double *a, int n);
void ATM_Dos(double *et, double *e, double *dos);
void ATM_Spectrum(double *et,double *at, double *e, double *spectrum);
void  Spe_Num_CBasis2Relation(
			      int SpeciesNum,int MaxL,int *Spe_Total_CNO,int **Spe_Num_CBasis,
			      int **Spe_Num_Relation);
void input_file_eg(char *file_eg,
		   int *mode, int *NonCol,
                   int *n, double *emin, double *emax, int *iemin,int *iemax,
		   int *SpinP_switch, int Kgrid[3], int *atomnum, int **WhatSpecies,
		   int *SpeciesNum, int **Spe_Total_CNO, int * Max_tnoA, int *MaxL,
		   int ***Spe_Num_CBasis, int ***Spe_Num_Relation, double *ChemP,
                   double **Angle0_Spin, double **Angle1_Spin,
		   double ******ko);
void input_file_ev( char *file_ev, int mode, int NonCol, int Max_tnoA,
		    int Kgrid[3], int SpinP_switch, int iemin, int iemax,
                    int atomnum,  int *WhatSpecies, int *Spe_Total_CNO,
		    double ********ev, double ChemP);
void input_main( int mode, int Kgrid[3], int atomnum,
		 int *method, int *todo,
		 double *gaussian,
		 int *pdos_n, int **pdos_atoms);

enum { TETRAHEDRON = 1, GAUSSIAN = 2, SAMPLED = 4 };

typedef struct {
  int mode, method, last_spin, kgrid[3], atoms, levels;
  int *species, *orbitals, max_l, **basis, **relation;
  double *****eigen, *******weight;
  double lower, upper, width;
  int samples;
  double *energy;
} Spectrum;

static void fail(const char *message)
{
  fprintf(stderr, "DosMain: %s\n", message);
  exit(EXIT_FAILURE);
}

static double *allocate_samples(int columns, int samples)
{
  if (columns<1 || samples<1 || (size_t)columns>SIZE_MAX/sizeof(double)/samples)
    fail("invalid spectrum size");
  double *values = calloc((size_t)columns*samples, sizeof(*values));
  if (!values) fail("cannot allocate spectrum");
  return values;
}

static void prepare_mesh(Spectrum *s)
{
  double count;
  if (s->method==SAMPLED) count = s->levels;
  else if (s->method==TETRAHEDRON) count = (s->upper-s->lower)/(0.001/eV2Hartree);
  else {
    if (!isfinite(s->width) || s->width<=0.0) fail("expected a positive Gaussian width");
    count = (s->upper-s->lower)/s->width*5.0;
  }
  if (!isfinite(count) || count<2.0 || count>INT_MAX)
    fail("the energy mesh must contain at least two representable samples");
  s->samples = (int)count;
  s->energy = allocate_samples(1, s->samples);
  for (int i=0; i<s->samples; i++){
    double e = s->method==SAMPLED ? s->eigen[0][0][0][0][i]
                 : s->lower+(s->upper-s->lower)*(double)i/(s->samples-1);
    if (!isfinite(e) || (i && e<=s->energy[i-1]))
      fail("expected a finite increasing energy mesh");
    s->energy[i] = e;
  }
}

/* All grids are uniform. For stored spectra, recover the spacing from
   the endpoints to reduce the effect of rounding in the text input. */
static void write_spectrum(const Spectrum *s, const char *path, double *density[2])
{
  int n = s->samples;
  double step = (s->energy[n-1]-s->energy[0])/(n-1)*eV2Hartree;
  double *area = allocate_samples(s->last_spin+1, n);
  for (int spin=0; spin<=s->last_spin; spin++){
    if (!OpenMX_DOS_Integral(n, step, density[spin], area+(size_t)spin*n))
      fail("invalid integrated spectrum");
  }

  FILE *fp = fopen(path, "w");
  if (!fp){
    perror(path);
    exit(EXIT_FAILURE);
  }
  int ok = 1;
  for (int i=0; i<n && ok; i++){
    double energy = s->energy[i]*eV2Hartree;
    /* DosMain mirrors the down-spin density for plotting. Both
       integrals use the physical sign. Scalar data include both spins. */
    if (s->last_spin==1)
      ok = fprintf(fp, "%lf %lf %lf %lf %lf\n", energy, density[0][i], -density[1][i],
                   area[i], area[(size_t)n+i])>=0;
    else
      ok = fprintf(fp, "%lf %lf %lf\n", energy, 2.0*density[0][i], 2.0*area[i])>=0;
  }
  if (ferror(fp)) ok = 0;
  if (fclose(fp)) ok = 0;
  free(area);
  if (!ok){
    fprintf(stderr, "Cannot write spectrum to %s.\n", path);
    exit(EXIT_FAILURE);
  }
  printf("make %s\n", path);
}

static int orbitals(const Spectrum *s, int atom)
{
  return atom<0 ? 1 : s->orbitals[s->species[atom]];
}

/* The unprojected spectrum uses the sum of all orbital weights at a
   given state, including for noncollinear input. */
static double total_weight(const Spectrum *s, double ***weights, int level)
{
  double sum = 0.0;
  for (int a=0; a<s->atoms; a++){
    for (int i=0; i<orbitals(s, a); i++) sum += weights[a][i][level];
  }
  return sum;
}

/* Accumulate a Gaussian in the original finite window. The total DOS
   is normalized after the sum. Projection weights include this factor
   before accumulation, as in the original Gaussian calculation. */
static void add_peak(const Spectrum *s, double *dest, double energy,
                     double weight, int projected)
{
  const double span = s->upper-s->lower;
  double x = (energy-s->lower)/span*(s->samples-1);
  double radius = s->width*3.0/span*(s->samples-1)+3.0;
  if (!isfinite(x) || !isfinite(radius)) fail("invalid Gaussian sample");
  double center = trunc(x);
  double first = fmax(0.0, center-trunc(radius));
  double last = fmin(s->samples-1, center+trunc(radius));
  if (first>last) return;

  double norm = s->width*sqrt(PI);
  if (projected) norm *= eV2Hartree;
  for (int i=(int)first; i<=(int)last; i++){
    double offset = (energy-s->energy[i])/s->width;
    double kernel = exp(-offset*offset);
    dest[i] += projected && s->mode==5 ? weight*(kernel/norm) : weight*kernel/norm;
  }
}

static void local_gaussian(const Spectrum *s, int spin, int atom, double *dos)
{
  /* The divide-and-conquer solver supplies a separate spectrum for each atom. */
  for (int a=atom<0 ? 0 : atom; a<(atom<0 ? s->atoms : atom+1); a++){
    for (int level=0; level<Msize1[spin][a]; level++){
      double e = EigenE[spin][a][level];
      double *v = PDOS[spin][a][level];
      if (atom<0){
        double sum = 0.0;
        for (int i=0; i<orbitals(s, a); i++) sum += v[i];
        add_peak(s, dos, e, sum, 0);
      }
      else {
        for (int i=0; i<orbitals(s, a); i++)
          add_peak(s, dos+(size_t)i*s->samples, e, v[i], 1);
      }
    }
  }
}

static void add_tetrahedron(const Spectrum *s, double *dest, double *e,
                            double *projection, double weight)
{
  if (projection) OrderE(e, projection, 4);
  else OrderE0(e, 4);
  double first = (e[0]-s->lower)/(s->upper-s->lower)*(s->samples-1)-1.0;
  double last = (e[3]-s->lower)/(s->upper-s->lower)*(s->samples-1)+1.0;
  if (!isfinite(first) || !isfinite(last)) fail("invalid tetrahedron energy");
  first = fmax(0.0, trunc(first));
  last = fmin(s->samples-1, trunc(last));
  if (first>last) return;
  for (int i=(int)first; i<=(int)last; i++){
    double result = 0.0;
    if (projection) ATM_Spectrum(e, projection, &s->energy[i], &result);
    else ATM_Dos(e, &s->energy[i], &result);
    dest[i] += weight*result;
  }
}

static void tetrahedron_cell(const Spectrum *s, int spin, int atom, double *dos,
                             int i, int j, int k, int level)
{
  static const int vertex[6][4] = {
    {0,1,2,5}, {1,2,3,5}, {2,3,5,7}, {0,2,4,5}, {2,4,5,6}, {2,5,6,7}
  };
  const int *nk = s->kgrid;
  double energy[8], ***weights[8];
  for (int v=0; v<8; v++){
    int x = (i+v/4)%nk[0], y = (j+v/2%2)%nk[1], z = (k+v%2)%nk[2];
    energy[v] = s->eigen[spin][x][y][z][level];
    weights[v] = s->weight[spin][x][y][z];
  }
  /* Preserve the total DOS weight at the cell origin. Projected
     spectra use the four interpolated vertex weights instead. */
  double total = atom<0 ? total_weight(s, weights[0], level) : 1.0;
  for (int p=0; p<orbitals(s, atom); p++){
    for (int t=0; t<6; t++){
      double e[4], a[4];
      for (int c=0; c<4; c++){
        int v = vertex[t][c];
        e[c] = energy[v];
        if (atom>=0) a[c] = weights[v][atom][p][level];
      }
      add_tetrahedron(s, dos+(size_t)p*s->samples, e, atom<0 ? NULL : a, total);
    }
  }
}

/* Tetrahedra are accumulated band by band. Gaussian broadening processes
   all levels of each k point before moving to the next point. */
static void mesh_density(const Spectrum *s, int spin, int atom, double *dos)
{
  const int *nk = s->kgrid;
  const double scale = 1.0/((double)nk[0]*nk[1]*nk[2]);
  const int passes = s->method==TETRAHEDRON ? s->levels : 1;
  for (int pass=0; pass<passes; pass++){
    for (int i=0; i<nk[0]; i++){
      for (int j=0; j<nk[1]; j++){
        for (int k=0; k<nk[2]; k++){
          if (s->method==TETRAHEDRON){
            tetrahedron_cell(s, spin, atom, dos, i, j, k, pass);
            continue;
          }
          double ***v = s->weight[spin][i][j][k];
          for (int level=0; level<s->levels; level++){
            double e = s->eigen[spin][i][j][k][level];
            if (atom<0) add_peak(s, dos, e, total_weight(s, v, level), 0);
            else {
              for (int p=0; p<orbitals(s, atom); p++)
                add_peak(s, dos+(size_t)p*s->samples, e, scale*v[atom][p][level], 1);
            }
          }
        }
      }
    }
  }
}

/* Use one compact spectrum for a requested atom, indexed by orbital.
   The global atom number is used only to read the source weights. */
static void build_density(const Spectrum *s, int spin, int atom, double *dos)
{
  if (s->method==SAMPLED){
    double ***v = s->weight[spin][0][0][0];
    for (int p=0; p<orbitals(s, atom); p++){
      for (int i=0; i<s->samples; i++){
        double w = atom<0 ? total_weight(s, v, i) : v[atom][p][i];
        dos[(size_t)p*s->samples+i] = w/eV2Hartree;
      }
    }
    return;
  }

  if (s->mode==5) local_gaussian(s, spin, atom, dos);
  else mesh_density(s, spin, atom, dos);

  if (s->method==GAUSSIAN && atom>=0) return;
  double norm = eV2Hartree;
  if (s->mode!=5) norm = eV2Hartree*s->kgrid[0]*s->kgrid[1]*s->kgrid[2];
  if (s->method==TETRAHEDRON) norm *= 6.0;
  double factor = 1.0/norm;
  for (size_t i=0; i<(size_t)orbitals(s, atom)*s->samples; i++) dos[i] *= factor;
}

static void write_projection(const Spectrum *s, const char *name, int atom, int selected,
                             double *dos[2], double *sum[2])
{
  const int *relation = s->relation[s->species[atom]];
  for (int spin=0; spin<=s->last_spin; spin++){
    for (int i=0; i<s->samples; i++) sum[spin][i] = 0.0;
    for (int p=0; p<orbitals(s, atom); p++){
      if (selected && relation[p]!=selected) continue;
      const double *src = dos[spin]+(size_t)p*s->samples;
      for (int i=0; i<s->samples; i++) sum[spin][i] += src[i];
    }
  }
  write_spectrum(s, name, sum);
}

static void output(const Spectrum *s, const char *base, int atom)
{
  static const char angular[] = "spdfg";
  const char *method = s->method==TETRAHEDRON ? "Tetrahedron" : s->mode==6 ? "NEGF" : "Gaussian";
  char path[YOUSO10+64];
  double *dos[2], *sum[2];
  for (int spin=0; spin<=s->last_spin; spin++){
    dos[spin] = allocate_samples(orbitals(s, atom), s->samples);
    build_density(s, spin, atom, dos[spin]);
  }
  if (atom<0){
    snprintf(path, sizeof(path), "%s%sDOS.%s", base, *base ? "." : "", method);
    write_spectrum(s, path, dos);
  }
  else {
    for (int spin=0; spin<=s->last_spin; spin++) sum[spin] = allocate_samples(1, s->samples);
    int species = s->species[atom];
    for (int l=0; l<=s->max_l; l++){
      if (s->basis[species][l]<=0) continue;
      if (l>=(int)sizeof(angular)-1) fail("unsupported orbital label");
      for (int m=1; m<=2*l+1; m++){
        snprintf(path, sizeof(path), "%s.PDOS.%s.atom%d.%c%d", base, method, atom+1, angular[l], m);
        write_projection(s, path, atom, 100*l+m, dos, sum);
      }
    }
    snprintf(path, sizeof(path), "%s.PDOS.%s.atom%d", base, method, atom+1);
    write_projection(s, path, atom, 0, dos, sum);
    for (int spin=0; spin<=s->last_spin; spin++) free(sum[spin]);
  }
  for (int spin=0; spin<=s->last_spin; spin++) free(dos[spin]);
}

int main(int argc, char **argv)
{
  Spectrum s = {0};
  int n, noncol, first=0, last=0, nspecies, max_orbitals;
  int todo, count=0, *atoms=NULL;
  double mu, *theta=NULL, *phi=NULL;
  char base[YOUSO10];
  if (argc!=3) fail("usage: DosMain system.Dos.val system.Dos.vec");
  const char *name = strrchr(argv[1], '/');
  name = name ? name+1 : argv[1];
  size_t length = strcspn(name, ".");
  if (length>=sizeof(base)) fail("output name too long");
  memcpy(base, name, length);
  base[length] = '\0';

  input_file_eg(argv[1], &s.mode, &noncol, &n, &s.lower, &s.upper, &first, &last,
                &s.last_spin, s.kgrid, &s.atoms, &s.species, &nspecies, &s.orbitals,
                &max_orbitals, &s.max_l, &s.basis, &s.relation, &mu, &theta, &phi, &s.eigen);
  s.levels = last-first+1;
  input_file_ev(argv[2], s.mode, noncol, max_orbitals, s.kgrid, s.last_spin, first, last,
                s.atoms, s.species, s.orbitals, &s.weight, mu);
  input_main(s.mode, s.kgrid, s.atoms, &s.method, &todo, &s.width, &count, &atoms);
  prepare_mesh(&s);
  if (todo==1) output(&s, base, -1);
  else {
    for (int i=0; i<count; i++) output(&s, base, atoms[i]-1);
  }

  free(s.energy);
  free(atoms);
  return EXIT_SUCCESS;
}

/* input    int SpeciesNum,int MaxL,int *Spe_Total_CNO,int **Spe_Num_CBasis,
   output Spe_Num_Relation
*/
void  Spe_Num_CBasis2Relation(
			      int SpeciesNum,int MaxL,int *Spe_Total_CNO,int **Spe_Num_CBasis,
			      int **Spe_Num_Relation)
{
  int i,j,k,l,id;

  for (i=0;i<SpeciesNum;i++) {
    id=0;
    for (j=0;j<=MaxL;j++) {
      if (Spe_Num_CBasis[i][j]>0) {
	for (k=0;k<Spe_Num_CBasis[i][j];k++) {
	  for (l=0;l<2*j+1;l++) {
	    if (id>=Spe_Total_CNO[i]) fail("too many basis functions");
            Spe_Num_Relation[i][id++]=100*j+l+1;
	  }
	}
      }
    }
    if (id!=Spe_Total_CNO[i]) fail("inconsistent orbital and basis counts");
    for (j=0;j<Spe_Total_CNO[i];j++) {
      printf("%d ",Spe_Num_Relation[i][j]);
    }
    printf("\n");
  }


}





void input_file_eg(char *file_eg,
		   int *mode, int *NonCol,
                   int *n, double *emin, double *emax, int *iemin,int *iemax,
		   int *SpinP_switch, int Kgrid[3], int *atomnum, int **WhatSpecies,
		   int *SpeciesNum, int **Spe_Total_CNO, int * Max_tnoA, int *MaxL,
		   int ***Spe_Num_CBasis, int ***Spe_Num_Relation, double *ChemP,
                   double **Angle0_Spin, double **Angle1_Spin,
		   double ******ko)
{
  double r_vec[10], r_vec2[10];
  int i_vec[10], i_vec2[10];
  FILE *fp;
  int N_Spe_Num_CBasis, i_Spe_Num_CBasis[10];
  int j,k;
  int N_Spe_Num_Relation, i_Spe_Num_Relation[10];
  int N_ko, i_ko[10];
  int i,i1,j1,k1,ie,spin;

  if (!input_open(file_eg)) exit(EXIT_FAILURE);

  /*****************************************
   mode

    1: normal for cluster and band
    2:
    3:
    4:
    5: DC, GDC, and Krylov
    6: NEGF
    7: Gaussian DOS for collinear case
  *****************************************/

  input_int("mode",mode,1);

  /*****************************************
   NonCol

    0: collinear calc.
    1: non-collinear calc.
  *****************************************/

  input_int("NonCol",NonCol,0);

  input_int("Nspin",SpinP_switch,0);
  if (*SpinP_switch<0 || *SpinP_switch>1 || (*NonCol && *SpinP_switch!=1))
    fail("invalid spin dimensions");
  r_vec2[0]=0.0; r_vec2[1]=0.0;
  input_doublev("Erange",2,r_vec,r_vec2);
  *emin=r_vec[0]; *emax=r_vec[1];

  input_int("atomnum",atomnum,0);
  if (*atomnum<=0) fail("invalid atom count");

  *WhatSpecies = (int*)malloc(sizeof(int)*(*atomnum));
  if ( (fp=input_find("<WhatSpecies")) != NULL ) {
    for (i=0;i<*atomnum;i++) {
	if (fscanf(fp, "%d", &(*WhatSpecies)[i])!=1) fail("invalid species index");
    }
    if (!input_last("WhatSpecies>")) {
	printf("format error near WhatSpecies>\n");
	exit(10);
    }
  }
  else {
    printf("<WhatSpecies is not found\n");
    exit(10);
  }

  input_int("SpeciesNum",SpeciesNum,0);
  if (*SpeciesNum<=0) fail("invalid species count");
  for (int a=0; a<*atomnum; a++)
    if ((*WhatSpecies)[a]<0 || (*WhatSpecies)[a]>=*SpeciesNum) fail("unknown species index");
  *Spe_Total_CNO= (int*)malloc(sizeof(int)*(*SpeciesNum));
  if ( (fp=input_find("<Spe_Total_CNO")) != NULL ) {
    for (i=0;i<*SpeciesNum;i++) {
	if (fscanf(fp, "%d", &(*Spe_Total_CNO)[i])!=1 || (*Spe_Total_CNO)[i]<=0)
        fail("invalid orbital count");
    }
    if (!input_last("Spe_Total_CNO>")) {
	printf("format error near Spe_Total_CNO>\n");
	exit(10);
    }
  }
  else {
    printf("<Spe_Total_CNO is not found\n");
    exit(10);
  }

  *Max_tnoA = (*Spe_Total_CNO)[0];
  for (i=1;i<*SpeciesNum;i++) {
    if ( *Max_tnoA  < (*Spe_Total_CNO)[i] ) *Max_tnoA=(*Spe_Total_CNO)[i];
  }
  printf("Max of Spe_Total_CNO = %d\n",*Max_tnoA);

  input_int("MaxL",MaxL,4);
  if (*MaxL<0 || *MaxL>4) fail("unsupported angular momentum");
  N_Spe_Num_CBasis=2; i_Spe_Num_CBasis[0]=*SpeciesNum; i_Spe_Num_CBasis[1]=*MaxL+1;
  *Spe_Num_CBasis=(int**)malloc_multidimarray("int",N_Spe_Num_CBasis, i_Spe_Num_CBasis);
  if ( (fp=input_find("<Spe_Num_CBasis")) != NULL ) {
    for (i=0;i<*SpeciesNum;i++) {
	for (j=0;j<=*MaxL;j++) {
	  if (fscanf(fp, "%d", &(*Spe_Num_CBasis)[i][j])!=1 || (*Spe_Num_CBasis)[i][j]<0)
          fail("invalid basis count");
	}
    }
    if (!input_last("Spe_Num_CBasis>")) {
	printf("format error near Spe_Num_CBasis>\n");
	exit(10);
    }
  }
  else {
    printf("<Spe_Num_CBasis is not found\n");
    exit(10);
  }

  /* relation, index to orbital, 0->s, 1->p ... and so on. */
  N_Spe_Num_Relation=2; i_Spe_Num_Relation[0]=*SpeciesNum; i_Spe_Num_Relation[1]=*Max_tnoA;
  *Spe_Num_Relation=(int**)malloc_multidimarray("int",N_Spe_Num_Relation, i_Spe_Num_Relation);
  Spe_Num_CBasis2Relation(*SpeciesNum,*MaxL,*Spe_Total_CNO,*Spe_Num_CBasis, *Spe_Num_Relation);

  input_double("ChemP",ChemP,0.0);

  if (*NonCol==1){
    *Angle0_Spin = (double*)malloc(sizeof(double)*(*atomnum));
    *Angle1_Spin = (double*)malloc(sizeof(double)*(*atomnum));
    if ( (fp=input_find("<SpinAngle")) !=NULL ) {
      for (i=0; i<*atomnum; i++) {
	  if (fscanf(fp, "%lf %lf", &(*Angle0_Spin)[i], &(*Angle1_Spin)[i])!=2)
          fail("invalid spin angles");
	}
	if (!input_last("SpinAngle>")) {
	  printf("format error near SpinAngle>\n");
	  exit(10);
	}
    }
    else {
	printf("<SpinAngle is not found\n");
	exit(10);
    }
  }

  if (*mode!=5){
    input_int("N",n,0);
    i_vec2[0]=i_vec2[1]=i_vec2[2]=0;
    if (input_intv("irange",2,i_vec,i_vec2)!=1 || i_vec[0]<0 ||
        i_vec[0]>i_vec[1] || i_vec[1]==INT_MAX) fail("invalid eigenvalue range");
    *iemin=i_vec[0]; *iemax=i_vec[1];
    if (input_intv("Kgrid",3,Kgrid,i_vec2)!=1 || Kgrid[0]<1 || Kgrid[1]<1 || Kgrid[2]<1)
      fail("invalid k-point grid");

    if ( (fp=input_find("<Eigenvalues")) != NULL ) {
      N_ko=5;
      i=0; i_ko[i++]=*SpinP_switch+1;
      i_ko[i++]=Kgrid[0]; i_ko[i++]=Kgrid[1]; i_ko[i++]=Kgrid[2]; i_ko[i++]= *iemax-*iemin+1;
      *ko=(double*****)malloc_multidimarray("double", N_ko,i_ko);

      for (i=0;i<Kgrid[0];i++) {
	for (j=0;j<Kgrid[1];j++) {
	  for (k=0;k<Kgrid[2];k++) {
	    for (spin=0;spin<=*SpinP_switch;spin++) {
	      if (fscanf(fp,"%d%d%d",&i1,&j1,&k1)!=3 || i1<0 || i1>=Kgrid[0] ||
                  j1<0 || j1>=Kgrid[1] || k1<0 || k1>=Kgrid[2])
                fail("invalid k-point index");

	      for (ie=*iemin;ie<=*iemax;ie++) {
		if (fscanf(fp,"%lf",&(*ko)[spin][i1][j1][k1][ie-*iemin])!=1) fail("missing energy");
		/*   printf("%lf ",ko[spin][i1][j1][k1][ie-iemin]); */
		(*ko)[spin][i1][j1][k1][ie-*iemin]=(*ko)[spin][i1][j1][k1][ie-*iemin]-*ChemP;

	      }
	    } /* spin */
	  } /* k*/
	} /* j */
      } /* i */
      if (!input_last("Eigenvalues>")) {
	printf("format error near Eigenvalues>\n");
	exit(10);
      }
    } /* if */
    else {
      printf("cannot find <Eigenvalues\n");
      exit(10);
    }
  }

  if (input_close()) fail("cannot close input file");
}






void input_file_ev( char *file_ev, int mode, int NonCol, int Max_tnoA,
		    int Kgrid[3], int SpinP_switch, int iemin, int iemax,
                    int atomnum,  int *WhatSpecies, int *Spe_Total_CNO,
		    double ********ev, double ChemP)

{
  int N_ev, i_ev[10];
  int i,j,k,spin,ie,i1;
  int ii,jj,kk;
  int GA_AN, tnoA;
  int i_vec[10];
  float *fSD;
  char keyword[YOUSO10];
  FILE *fp;

  /*****************************************
          In case of divide-conquer
  *****************************************/

  if (mode==5){

    if (!input_open(file_ev)) exit(EXIT_FAILURE);

    /* Collinear files have one block per spin. Noncollinear blocks
       interleave the two projections of each eigenstate. */
    int channels = NonCol ? 2 : 1;
    Msize1 = calloc(SpinP_switch+1, sizeof(*Msize1));
    EigenE = calloc(SpinP_switch+1, sizeof(*EigenE));
    PDOS = calloc(SpinP_switch+1, sizeof(*PDOS));
    if (!Msize1 || !EigenE || !PDOS) fail("cannot allocate spin spectra");
    for (spin=0; spin<=SpinP_switch; spin++){
      Msize1[spin] = calloc(atomnum, sizeof(*Msize1[spin]));
      EigenE[spin] = calloc(atomnum, sizeof(*EigenE[spin]));
      PDOS[spin] = calloc(atomnum, sizeof(*PDOS[spin]));
      if (!Msize1[spin] || !EigenE[spin] || !PDOS[spin]) fail("cannot allocate atom spectra");
    }

    for (spin=0; spin<=SpinP_switch; spin+=channels){
      for (int a=0; a<atomnum; a++){
        int size = Spe_Total_CNO[WhatSpecies[a]];
        if (NonCol) sprintf(keyword, "<AN%d", a+1);
        else sprintf(keyword, "<AN%dAN%d", a+1, spin);
        fp = input_find(keyword);
        if (!fp) fail("missing atomic spectrum");

        int count = 0;
        for (int c=spin; c<spin+channels; c++){
          int *states = &Msize1[c][a];
          if (fscanf(fp,"%d",states)!=1 || *states<0 || (c!=spin && *states!=count))
            fail("inconsistent local spectrum sizes");
          count = *states;
          if (count){
            EigenE[c][a] = allocate_samples(1, count);
            PDOS[c][a] = calloc(count, sizeof(*PDOS[c][a]));
            if (!PDOS[c][a]) fail("cannot allocate local projections");
          }
        }

        for (int level=0; level<count; level++){
          int index;
          if (fscanf(fp,"%d",&index)!=1) fail("missing local level");
          for (int c=spin; c<spin+channels; c++){
            double value;
            if (fscanf(fp,"%lf",&value)!=1) fail("missing local energy");
            EigenE[c][a][level] = value-ChemP;
            PDOS[c][a][level] = allocate_samples(1, size);
          }
          for (int orbital=0; orbital<size; orbital++){
            for (int c=spin; c<spin+channels; c++){
              if (fscanf(fp,"%lf",&PDOS[c][a][level][orbital])!=1)
                fail("missing local projection");
            }
          }
        }
        strcat(keyword, ">");
        if (!input_last(keyword+1)) fail("missing atomic spectrum terminator");
      }
    }
    if (input_close()) fail("cannot close input file");

  }

  /*****************************************
         In case of cluster and band
  *****************************************/

  else {

    if ( (fp=fopen(file_ev,"rb"))==NULL ) {


      printf("cannot open a file %s\n", file_ev);
      exit(10);
    }

    N_ev=7;
    i=0; i_ev[i++]=SpinP_switch+1;
    i_ev[i++]=Kgrid[0]; i_ev[i++]=Kgrid[1]; i_ev[i++]=Kgrid[2];
    i_ev[i++] = atomnum ;  i_ev[i++] = Max_tnoA;
    i_ev[i++]= iemax-iemin+1;
    (*ev)=(double*******)malloc_multidimarray("double", N_ev,i_ev);

    fSD=(float*)malloc(sizeof(float)*Max_tnoA*2);
    if (!fSD) fail("cannot allocate projection buffer");

    /* Noncollinear records contain both spin projections of each atom. */
    const int channels = NonCol ? 2 : 1;
    for (i=0; i<Kgrid[0]; i++){
      for (j=0; j<Kgrid[1]; j++){
        for (k=0; k<Kgrid[2]; k++){
          for (spin=0; spin<=SpinP_switch; spin+=channels){
            for (ie=iemin; ie<=iemax; ie++){
              if (fread(i_vec, sizeof(int), 3, fp)!=3) fail("missing projection index");
              ii=i_vec[0]; jj=i_vec[1]; kk=i_vec[2];
              if (ii<0 || ii>=Kgrid[0] || jj<0 || jj>=Kgrid[1] || kk<0 || kk>=Kgrid[2])
                fail("invalid projection index");
              for (GA_AN=0; GA_AN<atomnum; GA_AN++){
                tnoA = Spe_Total_CNO[WhatSpecies[GA_AN]];
                size_t count = (size_t)channels*tnoA;
                if (fread(fSD, sizeof(float), count, fp)!=count) fail("incomplete projection data");
                for (int c=0; c<channels; c++){
                  for (i1=0; i1<tnoA; i1++)
                    (*ev)[spin+c][ii][jj][kk][GA_AN][i1][ie-iemin] = fSD[c*tnoA+i1];
                }
              }
            }
          }
        }
      }
    }

    free(fSD);
    if (fclose(fp)) fail("cannot close projection data");
  }


}



void input_main( int mode, int Kgrid[3], int atomnum,
		 int *method, int *todo,
		 double *gaussian,
		 int *pdos_n, int **pdos_atoms)
{
  char line[1000];
  if (mode==6 || mode==7) *method = SAMPLED;
  else if (mode==5 || (Kgrid[0]==1 && Kgrid[1]==1 && Kgrid[2]==1)) *method = GAUSSIAN;
  else {
    printf("Which method do you use?, Tetrahedron(1), Gaussian Broadening(2)\n");
    if (!fgets(line, sizeof(line), stdin) || sscanf(line,"%d",method)!=1 ||
        (*method!=TETRAHEDRON && *method!=GAUSSIAN)) fail("invalid integration method");
  }
  if (*method==GAUSSIAN){
    printf("Please input a value of gaussian (double) (eV)\n");
    if (!fgets(line, sizeof(line), stdin) || sscanf(line,"%lf",gaussian)!=1)
      fail("missing Gaussian width");
    *gaussian /= eV2Hartree;
  }
  printf("Do you want Dos(1) or PDos(2)?\n");
  if (!fgets(line, sizeof(line), stdin) || sscanf(line,"%d",todo)!=1 ||
      (*todo!=1 && *todo!=2)) fail("invalid DOS selection");
  if (*todo==1) return;

  printf("Number of atoms=%d\n", atomnum);
  if (atomnum==1) strcpy(line, "1");
  else {
    printf("Which atoms for PDOS : (1,...,%d), e.g. 1 2\n",atomnum);
    if (!fgets(line, sizeof(line), stdin) || (!strchr(line,'\n') && !feof(stdin)))
      fail("invalid atom list");
  }
  *pdos_n = 0;
  *pdos_atoms = malloc(sizeof(int)*(strlen(line)+1));
  if (!*pdos_atoms) fail("cannot allocate atom list");
  for (char *word=strtok(line," \t\r\n"); word; word=strtok(NULL," \t\r\n")){
    char *end;
    long atom = strtol(word, &end, 10);
    if (*end || atom<1 || atom>atomnum) fail("invalid PDOS atom number");
    (*pdos_atoms)[(*pdos_n)++] = (int)atom;
  }
  if (!*pdos_n) fail("empty PDOS atom list");
}
