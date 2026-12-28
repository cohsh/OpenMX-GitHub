/* Radial Fourier transforms for orbitals and pseudopotentials.
   Each transform enumerates its rows in the OpenMX 4.0 restart order.
   The same enumeration drives calculation, file access and distribution. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "openmx_common.h"
#include "radial_transform.h"
#include "radial_bessel.h"

/* Keep the quadrature scale outside the sum. The neutral potential uses
   a uniform mesh in sqrt(r), so its weights include the Jacobian 2 sqrt(r). */
typedef struct {
  int count;
  double scale;
  double *radius, *weight;
} RadialMesh;

static inline RadialMesh Transform_Mesh(int species, double lo, RadialRule rule)
{
  double hi = Spe_Atom_Cut1[species]+0.5;
  if (rule==SQUARED_RADIUS) {
    lo = sqrt(lo);
    hi = sqrt(hi);
  }
  RadialMesh m;
  m.count = rule==GAUSS_RADIUS ? GL_Mesh : OneD_Grid+1;
  m.scale = rule==GAUSS_RADIUS ? 0.5*(hi-lo) : (hi-lo)/OneD_Grid;
  m.radius = Force_Buffer(m.count, 2*sizeof(double), 0);
  m.weight = m.radius+m.count;
  for (int i=0; i<m.count; ++i) {
    const double x = rule==GAUSS_RADIUS
                   ? 0.5*((hi-lo)*GL_Abscissae[i]+(hi+lo)) : lo+i*m.scale;
    const double r = rule==SQUARED_RADIUS ? x*x : x;
    m.radius[i] = r;
    m.weight[i] = r*r*(rule==GAUSS_RADIUS ? GL_Weight[i] : Trapezoid_Weight(i));
    if (rule==SQUARED_RADIUS) m.weight[i] *= 2*x;
  }
  return m;
}

static inline double Radial_Integral(RadialMesh mesh, const double *weighted,
                                     const double *values, const double *other)
{
  double sum = 0;
  for (int i=0; i<mesh.count; ++i) {
    double term = weighted[i]*values[i];
    sum += other ? term*other[i] : term;
  }
  return mesh.scale*sum;
}

typedef struct {
  int l;
  double *output;
  const double *first, *second;
} TransformRow;

typedef struct Samples {
  struct Samples *next;
  double values[];
} Samples;

typedef enum { COMPUTE, READ_ROWS, WRITE_ROWS, DISTRIBUTE } Operation;

struct RadialWork {
  Operation operation;
  int rank, length, active, failed, limit;
  FILE *file;
  Samples *samples;
  double ***basis;
  size_t size, capacity;
  TransformRow *rows;
};

double *Radial_Samples(RadialTransform *t)
{
  if (!t->count) return NULL;
  Samples *s = Force_Buffer(1,sizeof(*s)+t->count*sizeof(double),0);
  s->next = t->work->samples;
  t->work->samples = s;
  return s->values;
}

double *Radial_Basis(RadialTransform *t, int l, int orbital)
{
  if (!t->count) return NULL;
  int species = t->species;
  RadialWork *w = t->work;
  if (!w->basis)
    w->basis = Force_Zeros(Spe_MaxL_Basis[species]+1,sizeof(*w->basis));
  if (!w->basis[l])
    w->basis[l] = Force_Zeros(Spe_Num_Basis[species][l],sizeof(**w->basis));
  if (!w->basis[l][orbital]) {
    double *values = Radial_Samples(t);
    for (int i=0; i<t->count; ++i)
      values[i] = RadialF(species,l,orbital,t->radius[i]);
    w->basis[l][orbital] = values;
  }
  return w->basis[l][orbital];
}

void Radial_Row(RadialTransform *t, int l, double *output,
                const double *first, const double *second)
{
  RadialWork *w = t->work;
  size_t n = w->length;
  switch (w->operation) {
  case READ_ROWS:
    if (w->failed) return;
    if (fread(output,sizeof(double),n,w->file)!=n) {
      w->failed = 1;
      return;
    }
    for (int i=0; i<w->active; ++i)
      if (!isfinite(output[i])) w->failed = 1;
    break;
  case WRITE_ROWS:
    if (fwrite(output,sizeof(double),n,w->file)!=n) w->failed = 1;
    return;
  case DISTRIBUTE:
    MPI_Bcast(output,w->length,MPI_DOUBLE,w->rank,mpi_comm_level1);
    return;
  case COMPUTE:
    if (w->size==w->capacity) {
      size_t capacity = w->capacity ? 2*w->capacity : 16;
      TransformRow *rows = Force_Buffer(capacity,sizeof(*rows),0);
      for (size_t j=0; j<w->size; ++j) rows[j] = w->rows[j];
      free(w->rows);
      w->rows = rows;
      w->capacity = capacity;
    }
    w->rows[w->size++] = (TransformRow){l,output,first,second};
    if (w->limit<l) w->limit = l;
    break;
  }
  /* Uniform radial transforms have a padded restart record. */
  for (int i=w->active; i<w->length; ++i) output[i] = 0;
}

static void transform_species(int species, RadialRule rule, double lo,
                              RadialRows rows, RadialWork *w)
{
  RadialMesh mesh = Transform_Mesh(species,lo,rule);
  RadialTransform t = {species,mesh.count,mesh.radius,w};
  w->operation = COMPUTE;
  w->size = 0;
  w->limit = 0;
  rows(&t);
  const double *wave = rule==LINEAR_RADIUS ? NormK : GL_NormK;
  const int count = w->size ? w->active : 0;
#pragma omp parallel if(count)
  {
    BesselTable table = {0};
#pragma omp for schedule(static,1)
    for (int k=0; k<count; ++k) {
      Tabulate_Bessel(&table,w->limit,wave[k],mesh.count,mesh.radius,0,0,mesh.weight);
      for (size_t j=0; j<w->size; ++j) {
        TransformRow row = w->rows[j];
        row.output[k] = Radial_Integral(mesh,table.value[row.l],row.first,row.second);
      }
    }
    Free_Bessel_Table(&table);
  }
  if (w->basis) {
    for (int l=0; l<=Spe_MaxL_Basis[species]; ++l) free(w->basis[l]);
    free(w->basis);
    w->basis = NULL;
  }
  while (w->samples) {
    Samples *s = w->samples;
    w->samples = s->next;
    free(s);
  }
  free(mesh.radius);
}

static int restart_rows(RadialWork *w, RadialRows rows, const char *suffix, Operation op)
{
  const char *name = op==READ_ROWS ? restart_filename : filename;
  char path[YOUSO10];
  int n = snprintf(path,sizeof(path),"%s%s_rst",filepath,name);
  if (n<0 || (size_t)n>=sizeof(path)) return 0;
  if (op==WRITE_ROWS) mkdir(path,0775);
  int tail = snprintf(path+n,sizeof(path)-n,"/%s.%s",name,suffix);
  if (tail<0 || (size_t)tail>=sizeof(path)-n) return 0;
  w->file = fopen(path,op==READ_ROWS ? "rb" : "wb");
  if (!w->file) return 0;
  w->operation = op;
  w->failed = 0;
  for (int s=0; s<SpeciesNum && !w->failed; ++s)
    rows(&(RadialTransform){s,0,NULL,w});
  if (op==READ_ROWS && (fgetc(w->file)!=EOF || ferror(w->file))) w->failed = 1;
  if (fclose(w->file)) w->failed = 1;
  return !w->failed;
}

void Run_Radial_Transform(const char *label, const char *description,
                          const char *suffix, RadialRule rule, int pao_grid,
                          RadialRows rows)
{
  int rank, loaded = 0;
  MPI_Comm_rank(mpi_comm_level1,&rank);
  if (rank==Host_ID && MYID_MPI_COMM_WORLD==Host_ID && level_stdout>0)
    printf("%-18sFourier transform of %s\n",label,description);

  RadialWork work = {0};
  work.active = rule==LINEAR_RADIUS ? Ngrid_NormK : GL_Mesh;
  work.length = rule==LINEAR_RADIUS ? List_YOUSO[15] : GL_Mesh;
  if (Scf_RestartFromFile==1) {
    /* A short read must switch every rank to recomputation. */
    if (rank==Host_ID) loaded = restart_rows(&work,rows,suffix,READ_ROWS);
    MPI_Bcast(&loaded,1,MPI_INT,Host_ID,mpi_comm_level1);
    if (!loaded && rank==Host_ID)
      printf("%s Recomputing missing or invalid restart data.\n",label);
  }
  if (!loaded) {
    for (int i=0; i<MSpeciesNum; ++i) {
      int s = Species_Top[rank]+i;
      double lo = pao_grid ? Spe_PAO_RV[s][0] : Spe_VPS_RV[s][0];
      transform_species(s,rule,lo,rows,&work);
    }
    free(work.rows);
  }
  work.operation = DISTRIBUTE;
  for (int owner=0; owner<Num_Procs2; ++owner) {
    work.rank = loaded ? Host_ID : owner;
    for (int s=Species_Top[owner]; s<=Species_End[owner]; ++s)
      rows(&(RadialTransform){s,0,NULL,&work});
  }
  if (!loaded && Scf_RestartToFile && rank==Host_ID &&
      !restart_rows(&work,rows,suffix,WRITE_ROWS))
    fprintf(stderr,"%s Could not save radial transforms.\n",label);
}
