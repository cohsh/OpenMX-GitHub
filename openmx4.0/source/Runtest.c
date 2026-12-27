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
#include <spawn.h>
#include <sys/wait.h>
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

/* Columns follow the order of the force terms in both diagnostic reports. */
static const int terms[][7] = {
  {1,1,1,1,1,1,1},
  {0,0,0,0,0,0,0},
  {1,0,0,0,0,0,0},
  {1,1,0,0,0,0,0},
  {1,0,1,0,0,0,0},
  {1,0,0,1,0,0,0},
  {1,0,0,0,1,0,0},
  {1,0,0,0,0,1,0},
  {1,0,0,0,0,0,1}
};
enum { FLAG_COUNT = sizeof(terms)/sizeof(terms[0]) };

int OpenMX_ConsistencyFlag(const char *value)
{
  if (!value || !value[0] || value[1]) return -1;
  int flag = value[0]-'0';
  return 0<=flag && flag<FLAG_COUNT ? flag : -1;
}

void OpenMX_SetForceTerms(int flag)
{
  if (flag<0 || FLAG_COUNT<=flag){
    fprintf(stderr, "Invalid force term selection.\n");
    MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
    exit(EXIT_FAILURE);
  }
  const int *row = terms[flag];
  F_Kin_flag = row[0];
  F_NL_flag = row[1];
  F_VNA_flag = row[2];
  F_dVHart_flag = row[3];
  F_Vxc_flag = row[4];
  F_VEF_flag = row[5];
  F_U_flag = row[6];
}

int OpenMX_TestCommand(int argc, char *argv[])
{
  int forces = strcmp(argv[1], "-forcetest")==0;
  if (forces || strcmp(argv[1], "-stresstest")==0){
    int flag = OpenMX_ConsistencyFlag(argc>2 ? argv[2] : NULL);
    if (flag<0 || argc>4){
      if (MYID_MPI_COMM_WORLD==Host_ID) fprintf(stderr, "Invalid arguments for %s.\n", argv[1]);
      return -1;
    }
    if (forces){
      force_flag = flag;
      Force_test(argc, argv);
    }
    else {
      stress_flag = flag;
      Stress_test(argc, argv);
    }
    return 1;
  }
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

static int list_inputs(const char *directory, struct dirent ***entries)
{
  int n = scandir(directory, entries, is_input, compare_names);
  if (n<0) perror(directory);
  else if (!n) fprintf(stderr, "No inputs in %s.\n", directory);
  else printf(" %2d dat files are found in the directory '%s'.\n\n\n", n, directory);
  return n;
}

static void release_inputs(int count, struct dirent **entries)
{
  for (int i=0; i<count; i++) free(entries[i]);
  if (count>=0) free(entries);
}

static int input_path(char *path, const char *directory, const struct dirent *entry)
{
  int n = snprintf(path, YOUSO10, "%s/%s", directory, entry->d_name);
  if (n>=0 && n<YOUSO10) return 1;
  fprintf(stderr, "Test input path is too long.\n");
  path[0] = '\0';
  return 0;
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

static const char *consistency_path(int stress)
{
  return stress ? "stresstest.result" : "forcetest.result";
}

/* The host appends one complete diagnostic record per input. */
static void write_consistency(int stress, const char *input, double step,
                              const double *analytic, const double *numerical)
{
  if (MYID_MPI_COMM_WORLD!=Host_ID) return;
  const char *path = consistency_path(stress);
  FILE *out = independent_file(path) ? fopen(path, "a") : NULL;
  if (out){
    fprintf(out, "\n%s\n  flag=%2d\n", input, stress ? stress_flag : force_flag);
    const int width = 15;
    fprintf(out, "%s\n", stress
        ? "  Numerical stress tensor = (Utot(s+dep)-Utot(s-dep))/(2*dep)"
        : "  Numerical force= -(Utot(s+ds)-Utot(s-ds))/(2*ds)");
    fprintf(out, "  %s=%*.10f\n", stress ? "dep" : "ds", width, step);
    if (stress) fprintf(out, "  Stress tensor\n");
    else {
      fprintf(out, "  Forces (Hartree/Bohr) on atom 1\n");
      fprintf(out, "                               x              y               z\n");
    }
    const char *tensors[] = {"Analytic stress", "Numerical stress", "Diff"};
    const char *vectors[] = {"Analytic force", "Numerical force", "diff"};
    for (int k=0; k<3; k++){
      if (stress) fprintf(out, "  %s\n", tensors[k]);
      else fprintf(out, "  %-20s", vectors[k]);
      for (int i=0; i<(stress ? 9 : 3); i++){
        double a = analytic[i], b = numerical[i];
        fprintf(out, " %*.12f%s", width, k==0 ? a : k==1 ? b : a-b, stress ? " " : "");
        if (i%3==2) fputc('\n', out);
      }
    }
    int ok = !ferror(out);
    if (fclose(out)==0 && ok) return;
  }
  fprintf(stderr, "Cannot append a consistency record to %s.\n", path);
  MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
  exit(EXIT_FAILURE);
}

/* All sample energies must belong to converged electronic states. */
int OpenMX_ConsistencyStep(int md, int stress)
{
  if (md==1) OpenMX_SetForceTerms(stress ? stress_flag : force_flag);
  else Scf_RestartFromFile = 0;
  truncation(md, 1);
  if (stress) DFT(md, 0);
  else DFT_Step(md);
  int ok = scf_convergence_flag==1;
  MPI_Allreduce(MPI_IN_PLACE, &ok, 1, MPI_INT, MPI_MIN, mpi_comm_level1);
  if (!ok && MYID_MPI_COMM_WORLD==Host_ID)
    fprintf(stderr, "Unconverged consistency calculation at step %d.\n", md);
  return ok;
}

int OpenMX_Differences(const char *input, int stress, double step, const double *analytic,
                       const void *reference, OpenMX_Perturbation perturb)
{
  double numerical[9];
  for (int component=0; component<(stress ? 9 : 3); component++){
    double energy[2];
    for (int side=0; side<2; side++){
      perturb(component, side, step, reference);
      if (!OpenMX_ConsistencyStep(2+side, stress)) return EXIT_FAILURE;
      energy[side] = Utot;
    }
    numerical[component] = (stress ? 0.5 : -0.5)*(energy[1]-energy[0])/step;
  }
  int ok = 1;
  for (int i=0; i<(stress ? 9 : 3); i++)
    if (!isfinite(analytic[i]) || !isfinite(numerical[i])) ok = 0;
  MPI_Allreduce(MPI_IN_PLACE, &ok, 1, MPI_INT, MPI_MIN, mpi_comm_level1);
  if (!ok){
    if (MYID_MPI_COMM_WORLD==Host_ID) fprintf(stderr, "Nonfinite consistency result.\n");
    return EXIT_FAILURE;
  }
  write_consistency(stress, input, step, analytic, numerical);
  return EXIT_SUCCESS;
}

static int write_terms(const char *path)
{
  static const char *labels[] = {"Kinetic", "Non-local", "Neutral atom", "diff Hartree",
                                 "Ex-Corr", "E. Field", "Hubbard U"};
  FILE *out = independent_file(path) ? fopen(path, "w") : NULL;
  if (!out) return 0;
  fprintf(out, "\n %-14s", "flag");
  for (int i=0; i<FLAG_COUNT; i++) fprintf(out, "%2d  ", i);
  fprintf(out, "\n\n");
  for (size_t j=0; j<sizeof(labels)/sizeof(labels[0]); j++){
    fprintf(out, " %-14s", labels[j]);
    for (int i=0; i<FLAG_COUNT; i++) fprintf(out, "%2d  ", terms[i][j]);
    fprintf(out, "\n");
  }
  fprintf(out, "\n\n");
  int ok = !ferror(out);
  return fclose(out)==0 && ok;
}

/* Preserve the optional launcher form "mpirun -np N ./openmx -nt T".
   Each input remains a single argument, even when its name contains spaces. */
static int run_diagnostics(int argc, char *argv[], int stress)
{
  extern char **environ;
  const char *directory = stress ? "stress_example" : "force_example";
  const char *report = consistency_path(stress);
  char path[YOUSO10], *args[10], *launcher = NULL;
  int n = 0;
  if (argc==4){
    launcher = strdup(argv[3]);
    if (!launcher) return 0;
    char *state;
    for (char *word=strtok_r(launcher, " \t", &state); word;
         word=strtok_r(NULL, " \t", &state)){
      if (n==6){
        free(launcher);
        return 0;
      }
      args[n++] = word;
    }
    if (!n){
      free(launcher);
      return 0;
    }
  }
  else args[n++] = argv[0];

  int at = n>4 ? 4 : n;
  if (n>=3 && strcmp(args[n-2], "-nt")==0) at = n-2;
  memmove(args+at+1, args+at, (n-at)*sizeof(*args));
  args[at] = path;
  args[n+1] = stress ? "-stresstest2" : "-forcetest2";
  args[n+2] = argv[2];
  args[n+3] = NULL;

  struct dirent **entries = NULL;
  int count = list_inputs(directory, &entries);
  int ok = count>0 && write_terms(report);
  for (int i=0; ok && i<count; i++){
    ok = input_path(path, directory, entries[i]);
    if (!ok) break;
    struct stat before, after;
    if (stat(report, &before)){
      ok = 0;
      break;
    }
    pid_t child, finished;
    int error = posix_spawnp(&child, args[0], NULL, NULL, args, environ);
    if (error){
      fprintf(stderr, "Cannot start %s: %s\n", args[0], strerror(error));
      ok = 0;
      break;
    }
    int status;
    do finished = waitpid(child, &status, 0); while (finished<0 && errno==EINTR);
    ok = finished==child && WIFEXITED(status) && WEXITSTATUS(status)==0
      && stat(report, &after)==0 && after.st_size>before.st_size;
    if (!ok) fprintf(stderr, "Consistency test failed for %s.\n", path);
  }
  if (ok) printf("Consistency results are in %s.\n", report);
  release_inputs(count, entries);
  free(launcher);
  return ok;
}

static void consistency_suite(int argc, char *argv[], int stress)
{
  OpenMX_PrintBanner();
  int ok = 0;
  if (MYID_MPI_COMM_WORLD==Host_ID) ok = run_diagnostics(argc, argv, stress);
  MPI_Bcast(&ok, 1, MPI_INT, Host_ID, mpi_comm_level1);
  if (!ok){
    if (MYID_MPI_COMM_WORLD==Host_ID) fprintf(stderr, "Could not complete %s.\n", argv[1]);
    MPI_Finalize();
    exit(EXIT_FAILURE);
  }
}

void Force_test(int argc, char *argv[])
{
  consistency_suite(argc, argv, 0);
}

void Stress_test(int argc, char *argv[])
{
  consistency_suite(argc, argv, 1);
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

    Num_DatFiles = list_inputs(input_dir, &entries);
  }
  MPI_Bcast(&Num_DatFiles, 1, MPI_INT, Host_ID, mpi_comm_level1);
  if (Num_DatFiles<=0) failed = 1;

  for (i=0; i<Num_DatFiles; i++){
    struct OpenMX_TestFiles files = {
      .directory = input_dir,
      .count = strcasecmp(mode, "CDDF")==0 ? 3 : 1
    };
    double start;
    if (myid==Host_ID) input_path(fname_dat, input_dir, entries[i]);
    MPI_Bcast(fname_dat, YOUSO10, MPI_CHAR, Host_ID, mpi_comm_level1);
    if (!fname_dat[0]){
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
    release_inputs(Num_DatFiles, entries);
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
