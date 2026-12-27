/**********************************************************************
  Runtest.c:

     Runtest.c is a subroutine to check whether OpenMX runs normally 
     on many platforms or not by comparing the stored *.out and generated
     *.out on your machine.

  Log of Runtest.c:

     25/Oct/2004  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include "openmx_common.h"
#include "openmx_run.h"
#include "Inputtools.h"

static const struct {
  char *mode;
  const char *directory;
} suites[] = {
  {"S", "input_example"}, {"L", "large_example"},
  {"L2", "large2_example"}, {"L3", "large3_example"},
  {"G", "geoopt_example"}, {"C", "cellopt_example"},
  {"CWF", "cwf_example"}, {"WF", "wf_example"},
  {"NEGF", "negf_example"}, {"CDDF", "cddf_example"},
  {"DCLNO", "dclno_example"}
};

static const char *suffix(const char *mode)
{
  return strcmp(mode,"S")==0 ? "" : mode;
}

int OpenMX_TestCommand(int argc, char *argv[])
{
  int generate = strncmp(argv[1], "-maketest", 9)==0;
  if (!generate && strncmp(argv[1], "-runtest", 8)!=0) return 0;
  const char *option = argv[1] + (generate ? 9 : 8);
  for (size_t i=0; i<sizeof(suites)/sizeof(suites[0]); i++){
    char *mode = suites[i].mode;
    if (strcmp(option, suffix(mode))!=0) continue;
    if (!generate && !*option && NUMPROCS_MPI_COMM_WORLD>64){
      if (MYID_MPI_COMM_WORLD==Host_ID)
        fprintf(stderr, "The number of MPI processes for runtest is limited to 64.\n");
      return -1;
    }
    if (generate) Maketest(mode, argc, argv);
    else Runtest(mode, argc, argv);
    return 1;
  }
  if (MYID_MPI_COMM_WORLD==Host_ID) fprintf(stderr, "Unknown test suite %s.\n", argv[1]);
  return -1;
}

static int is_input(const struct dirent *entry)
{
  size_t n = strlen(entry->d_name);
  return n >= 4 && strcmp(entry->d_name + n - 4, ".dat")==0;
}

static int compare_names(const struct dirent **a, const struct dirent **b)
{
  return strcmp((*a)->d_name, (*b)->d_name);
}

void Runtest(char *mode, int argc, char *argv[])
{
  OpenMX_RunSuite(mode, argc, argv, 0);
}

typedef struct {
  int grid[3], atoms;
  double energy, force_sum, max_force_error, dm_func, spread, omega, channel, current, elapsed;
} TestResult;

static int read_number(const char *key, double *value)
{
  return input_double(key, value, 0.0)==1 && isfinite(*value);
}

static int read_forces(TestResult *result, int generated, double (*forces)[3])
{
  FILE *fp = input_find("<coordinates.forces");
  if (!fp || fscanf(fp, "%d", &result->atoms)!=1 || result->atoms!=atomnum || atomnum<=0 || !forces) return 0;
  result->force_sum = 0.0;
  for (int i=0; i<result->atoms; i++){
    int index;
    double x, y, z, f[3];
    if (fscanf(fp, "%d %*s %lf %lf %lf %lf %lf %lf",
               &index, &x, &y, &z, &f[0], &f[1], &f[2])!=7) return 0;
    if (index!=i+1 || !isfinite(x) || !isfinite(y) || !isfinite(z)) return 0;
    for (int j=0; j<3; j++){
      if (!isfinite(f[j])) return 0;
      if (generated) forces[i][j] = f[j];
      else result->max_force_error = fmax(result->max_force_error, fabs(f[j]-forces[i][j]));
    }
    result->force_sum += f[0] + f[1] + f[2];
  }
  return isfinite(result->force_sum) && isfinite(result->max_force_error)
      && input_last("coordinates.forces>");
}

/* Both outputs must supply every observable used in the comparison. */
static int read_result(const char *path, const char *mode, int generated, TestResult *result,
                       double (*forces)[3])
{
  int ok = input_open(path);
  if (!ok) return 0;
  if (generated) ok = read_number("Elapsed.Time.", &result->elapsed);

  if (strcasecmp(mode, "CDDF")!=0){
    const char *keys[] = {"Num.Grid1.", "Num.Grid2.", "Num.Grid3."};
    for (int i=0; ok && i<3; i++)
      ok = input_int(keys[i], &result->grid[i], 0)==1 && result->grid[i]>0;

    if (strcasecmp(mode, "CWF")==0)
      ok = ok && read_number("DM_func.", &result->dm_func);
    else if (strcasecmp(mode, "WF")==0)
      ok = ok && read_number("Sum.of.Spreads.", &result->spread)
              && read_number("Total.Omega.=", &result->omega);
    else {
      ok = ok && read_number("Utot.", &result->energy) && read_forces(result, generated, forces);
      /* The NEGF suite also contains electrode calculations using Band. */
      if (strcasecmp(mode, "NEGF")==0 && Solver==4)
        ok = ok && read_number("Sum.Eigentrans.k0.E0.S0", &result->channel)
                && read_number("Max.Currentdensity", &result->current);
    }
  }
  input_close();
  if (!ok) fprintf(stderr, "Incomplete or invalid test output in %s.\n", path);
  return ok;
}

/* Validate generated spectra before saving them. During comparison, require
   paired values and simultaneous end-of-file after the three header lines. */
static int read_spectrum(const char *source, const char *reference, double *sum)
{
  FILE *a = fopen(source, "r");
  FILE *b = reference ? fopen(reference, "r") : NULL;
  char line[1000];
  int ok = a && (!reference || b);
  int have_data = 0;
  for (int i=0; ok && i<3; i++)
    ok = fgets(line, sizeof(line), a) && (!b || fgets(line, sizeof(line), b));

  *sum = 0.0;
  while (ok){
    double x, y;
    int n = fscanf(a, "%lf", &x);
    int m = b ? fscanf(b, "%lf", &y) : n;
    if (n==EOF && m==EOF){
      ok = !ferror(a) && (!b || !ferror(b));
      break;
    }
    ok = n==1 && m==1 && isfinite(x) && (!b || isfinite(y));
    if (ok){
      have_data = 1;
      if (b) *sum += fabs(x-y);
    }
  }
  if (a) fclose(a);
  if (b) fclose(b);
  return ok && have_data && isfinite(*sum);
}

struct OpenMX_TestFiles {
  const char *directory;
  int count;
  char source[3][2*YOUSO10 + 16], reference[3][2*YOUSO10 + 16];
};

/* A link can alias a reference even when its parent directory is distinct. */
static int independent_file(const char *path)
{
  struct stat file;
  if (lstat(path, &file)) return errno==ENOENT;
  return S_ISREG(file.st_mode) && file.st_nlink==1;
}

int OpenMX_PrepareTest(struct OpenMX_TestFiles *files)
{
  const char *extensions[] = {"out", "df_re", "df_im"};
  struct stat output, reference;
  if (!*filename || strchr(filename, '/') || stat(filepath, &output) ||
      !S_ISDIR(output.st_mode) || stat(files->directory, &reference) ||
      (output.st_dev==reference.st_dev && output.st_ino==reference.st_ino)){
    fprintf(stderr, "Test outputs require a separate directory and a simple System.Name.\n");
    return 0;
  }
  if (files->count>1 && !CDDF_on){
    fprintf(stderr, "The CDDF suite requires dielectric function output.\n");
    return 0;
  }
  for (int i=0; i<files->count; i++){
    snprintf(files->source[i], sizeof(files->source[i]), "%s%s.%s", filepath, filename, extensions[i]);
    snprintf(files->reference[i], sizeof(files->reference[i]), "%s/%s.%s",
             files->directory, filename, extensions[i]);
    if (!independent_file(files->source[i]) || !independent_file(files->reference[i])){
      fprintf(stderr, "Test outputs and references must be separate regular files.\n");
      return 0;
    }
  }
  return 1;
}

static int process_results(FILE *report, const char *mode, const struct OpenMX_TestFiles *files,
                           const char *input, int number, double *total)
{
  const int optical = files->count>1;
  TestResult actual = {0}, expected = {0};
  double difference[2];

  const int need_forces = !optical && strcasecmp(mode, "CWF") && strcasecmp(mode, "WF");
  double (*forces)[3] = need_forces ? calloc(atomnum, sizeof(*forces)) : NULL;
  int ok = read_result(files->source[0], mode, 1, &actual, forces);
  if (ok && report && !optical)
    ok = read_result(files->reference[0], mode, 0, &expected, forces);
  free(forces);
  if (!ok) return 0;
  for (int i=1; i<files->count; i++){
    if (!read_spectrum(files->source[i], report ? files->reference[i] : NULL, &difference[i-1])) return 0;
  }

  if (!report){
    for (int i=0; i<files->count; i++){
      if (!OpenMX_SaveReference(files->source[i], files->reference[i])) return 0;
    }
    return 1;
  }

  *total += actual.elapsed;
  if (optical){
    const double scale = 10.0*(CDDF_max_eV-CDDF_min_eV);
    if (!isfinite(scale) || scale<=0.0) return 0;
    fprintf(report, "%4d  %-42.40s Elapsed time(s)=%8.2f  diff Real=%.17g  diff Imag=%.17g\n",
            number, input, actual.elapsed, difference[0]/scale, difference[1]/scale);
    return !ferror(report);
  }

  for (int i=0; i<3; i++){
    if (actual.grid[i]!=expected.grid[i]){
      fprintf(report, "  Invalid comparison due to the different number of grids.\n");
      fprintf(report, "  You may use a different radix for FFT.\n");
      return 0;
    }
  }

  fprintf(report, "%4d  %-32.30s Elapsed time(s)=%8.2f  ", number, input, actual.elapsed);
  if (strcasecmp(mode, "CWF")==0){
    fprintf(report, "diff DM_func=%.17g\n", fabs(actual.dm_func-expected.dm_func));
  }
  else if (strcasecmp(mode, "WF")==0){
    fprintf(report, "diff spread=%.17g  diff Omega=%.17g\n",
            fabs(actual.spread-expected.spread), fabs(actual.omega-expected.omega));
  }
  else {
    fprintf(report, "diff Utot=%.17g  diff Force=%.17g  max |dF|=%.17g\n",
            fabs(actual.energy-expected.energy), fabs(actual.force_sum-expected.force_sum),
            expected.max_force_error);
    if (strcasecmp(mode, "NEGF")==0 && Solver==4){
      fprintf(report, "                                       diff EigenChannel=%.17g  diff CurrentDensity=%.17g\n",
              fabs(actual.channel-expected.channel), fabs(actual.current-expected.current));
    }
  }
  return !ferror(report);
}

void OpenMX_RunSuite(char *mode, int argc, char *argv[], int generate)
{
  int Num_DatFiles = -1, i;
  double TotalTime = 0.0;
  char fname2[YOUSO10], fname_dat[YOUSO10] = {0};
  const char *input_dir = NULL;
  const int myid = MYID_MPI_COMM_WORLD;
  struct dirent **entries = NULL;
  int failed = 0;
  char *original = argv[1];

  for (size_t s=0; s<sizeof(suites)/sizeof(suites[0]); s++){
    if (strcasecmp(mode, suites[s].mode)==0) input_dir = suites[s].directory;
  }
  if (!input_dir) return;

  snprintf(fname2, sizeof(fname2), "runtest%s.result", suffix(mode));
  OpenMX_PrintBanner();
  if (myid==Host_ID){
    if (generate) printf("Generating references for runtest%s.\n", suffix(mode));
    else printf("Comparing calculated and reference files.\n");

    Num_DatFiles = scandir(input_dir, &entries, is_input, compare_names);
    if (Num_DatFiles < 0) perror(input_dir);
    else {
      if (Num_DatFiles==0) fprintf(stderr, "No inputs in %s.\n", input_dir);
      printf(" %2d dat files are found in the directory '%s'.\n\n\n",
             Num_DatFiles, input_dir);
    }
  }
  MPI_Bcast(&Num_DatFiles, 1, MPI_INT, Host_ID, mpi_comm_level1);
  if (Num_DatFiles<=0) failed = 1;

  for (i=0; i<Num_DatFiles; i++){
    struct OpenMX_TestFiles files = {
      .directory = input_dir,
      .count = strcasecmp(mode, "CDDF")==0 ? 3 : 1
    };
    double start;
    if (myid==Host_ID){
      int n = snprintf(fname_dat, sizeof(fname_dat), "%s/%s", input_dir, entries[i]->d_name);
      if (n < 0 || (size_t)n >= sizeof(fname_dat)) fname_dat[0] = '\0';
    }
    MPI_Bcast(fname_dat, YOUSO10, MPI_CHAR, Host_ID, mpi_comm_level1);
    if (!fname_dat[0]){
      if (myid==Host_ID) fprintf(stderr, "Test input path is too long.\n");
      failed = 1;
      break;
    }

    argv[1] = fname_dat;
#ifdef LEAK_DETECT
    leak_detect_init();
#endif
    dtime(&start);
    failed = OpenMX_RunCase(argc, argv, start, &files);
    argv[1] = original;
#ifdef LEAK_DETECT
    leak_detect_check();
#endif
    MPI_Allreduce(MPI_IN_PLACE, &failed, 1, MPI_INT, MPI_MAX, mpi_comm_level1);
    if (failed) break;

    if (myid==Host_ID){
      if (generate){
        failed = !process_results(NULL, mode, &files, fname_dat, i+1, &TotalTime);
        if (failed) fprintf(stderr, "Cannot save the reference for %s.\n", fname_dat);
      }
      else {
        FILE *report = independent_file(fname2) ? fopen(fname2, i==0 ? "w" : "a") : NULL;
        failed = !report || !process_results(report, mode, &files, fname_dat, i+1, &TotalTime);
        if (report){
          if (!failed && i==Num_DatFiles-1 && files.count==1){
            fprintf(report, "\n\nTotal elapsed time (s) %.2f\n", TotalTime);
          }
          if (fclose(report)) failed = 1;
        }
        if (failed) fprintf(stderr, "Comparison failed for %s.\n", fname_dat);
      }
    }
    MPI_Bcast(&failed, 1, MPI_INT, Host_ID, mpi_comm_level1);
    if (failed) break;
  }

  if (myid==Host_ID && Num_DatFiles>=0){
    for (i=0; i<Num_DatFiles; i++) free(entries[i]);
    free(entries);
    if (!failed){
      if (generate)
        printf("Generated out files are stored in the directory '%s'.\n", input_dir);
      else
        printf("The comparison can be found in a file '%s'.\n", fname2);
    }
  }

#ifdef LEAK_DETECT
  leak_detect_check();
#endif

  MPI_Barrier(mpi_comm_level1);
  MPI_Finalize();
  exit(failed ? EXIT_FAILURE : EXIT_SUCCESS);
}
