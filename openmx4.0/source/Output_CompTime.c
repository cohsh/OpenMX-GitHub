/**********************************************************************
  Output_CompTime.c:

     Report per-stage elapsed times for one calculation.

  Log of Output_CompTime.c:

     22/Nov/2001  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#if defined(__linux__) || defined(__APPLE__)
#include <sys/resource.h>
#endif
#include "openmx_common.h"
#include "openmx_profile.h"

enum {
  StepWidth = 10,
  TimeWidth = 12,
  TotalStage = 0,
  DFTStage = 3,
  SolverStage = 9,
  StressStage = 22,
  OtherStage = OPENMX_TIME_COUNT,
  ReportSize = OPENMX_TIME_COUNT + 1
};

/* Index by the producer's slot. Keep the historical display order
   independent of the order used to accumulate the DFT subtotal. */
static const char *const names[ReportSize] = {
  "Total Computational Time", "readfile", "truncation", "DFT", "MD_pac",
  "Set_OLP_Kin", "Set_Nonlocal", "Set_Hamiltonian", "Poisson",
  "Diagonalization", "Mixing_DM", "Force", "Total_Energy", "Set_Aden_Grid",
  "Set_Orbitals_Grid", "Set_Density_Grid", "Set_ProExpn_VNA", "RestartFileDFT",
  "Mulliken_Charge", "FFT(2D)_Density",
  "OutData", "HWF", /* HWF added by N. Yamaguchi */
  "Stress", "Others"
};
static const int dft_rows[] = {
  5, 6, 16, 7, 8, SolverStage, 10, 11, StressStage, 12, 13, 14, 15, 17, 18, 19
};
enum { DFTCount = sizeof(dft_rows)/sizeof(dft_rows[0]) };

/* Use one contiguous message per rank. Call counts and cache sizes fit
   exactly in a double for the supported solver dimensions and memory budget. */
enum {
  Seconds = ReportSize,
  Calls = Seconds + PROFILE_KERNELS,
  Resident = Calls + PROFILE_KERNELS,
  Cache = Resident + PROFILE_POINTS,
  SampleSize = Cache + 1
};
static int profiling;
static double sample[SampleSize];

void OpenMX_ProfileMemory(enum ProfilePoint point)
{
#if defined(__linux__) || defined(__APPLE__)
  if (profiling){
    struct rusage usage;
    if (getrusage(RUSAGE_SELF, &usage)==0 && usage.ru_maxrss>0){
      long peak = usage.ru_maxrss;
#ifdef __APPLE__
      peak = 1 + (peak-1)/1024;
#endif
      sample[Resident+point] = (double)peak;
    }
  }
#else
  (void)point;
#endif
}

void OpenMX_ResetTimes(int allow_profile)
{
  memset(CompTime, 0, sizeof(CompTime));
  profiling = 0;
  if (!allow_profile) return;

  /* The host selects the mode for the complete calculation communicator. */
  if (MYID_MPI_COMM_WORLD==Host_ID){
    const char *option = getenv("OPENMX_PROFILE");
    profiling = option && strcmp(option, "1")==0;
  }
  MPI_Bcast(&profiling, 1, MPI_INT, Host_ID, mpi_comm_level1);
  if (profiling){
    memset(sample, 0, sizeof(sample));
    for (int i=0; i<PROFILE_POINTS; i++) sample[Resident+i] = -1.0;
    OpenMX_ProfileMemory(PROFILE_START);
  }
}

void OpenMX_ProfileCache(size_t bytes)
{
  if (profiling && bytes>sample[Cache]) sample[Cache] = (double)bytes;
}

int OpenMX_ProfileEnabled(void)
{
  return profiling;
}

double OpenMX_StartTimer(int verbose)
{
  return profiling || verbose ? MPI_Wtime() : 0.0;
}

void OpenMX_RecordDuration(enum ProfileKernel kernel, double elapsed)
{
  if (profiling){
    sample[Seconds+kernel] += elapsed;
    sample[Calls+kernel] += 1.0;
  }
}

double OpenMX_StopTimer(enum ProfileKernel kernel, double start, int verbose)
{
  if (!profiling && !verbose) return 0.0;
  double elapsed = MPI_Wtime()-start;
  OpenMX_RecordDuration(kernel, elapsed);
  return elapsed;
}

void OpenMX_ProfileBarrier(enum ProfileKernel kernel)
{
  double start = OpenMX_StartTimer(0);
  MPI_Barrier(mpi_comm_level1);
  OpenMX_StopTimer(kernel, start, 0);
}

static void write_profile(FILE *fp, const double *all, int ranks)
{
  static const char *const kernels[PROFILE_KERNELS] = {
    "Band_Assemble", "Band_OverlapSolve", "Band_HamiltonianSolve", "Band_Transform",
    "Band_BackTransform", "Band_Pack", "Band_Redistribute", "Band_Exchange",
    "Output_Density", "Output_Veff", "Output_Vhart", "Band_Path", "Band_DOS",
#define FORCE_NAME(key, label) "Force_" label,
    OPENMX_FORCE_KERNELS(FORCE_NAME)
#undef FORCE_NAME
    "Band_DensityMatrix",
#define SCF_NAME(key, label) label,
    OPENMX_SCF_KERNELS(SCF_NAME)
#undef SCF_NAME
  };
  static const char *const points[PROFILE_POINTS] = {
    "Start", "Input", "Init", "Truncation", "DFT", "Output", "ForceStart", "ForceEnd"
  };
  fprintf(fp, "\n<OpenMX.Profile\nversion 2 %d %d %d\n",
          ReportSize, PROFILE_KERNELS, PROFILE_POINTS);
  for (int rank=0; rank<ranks; rank++){
    const double *row = all+(size_t)rank*SampleSize;
    fprintf(fp, "rank %d\n", rank);
    for (int i=0; i<ReportSize; i++)
      fprintf(fp, "stage %.17g %s\n", row[i], names[i]);
    for (int i=0; i<PROFILE_KERNELS; i++)
      fprintf(fp, "kernel %.0f %.17g %s\n", row[Calls+i], row[Seconds+i], kernels[i]);
    for (int i=0; i<PROFILE_POINTS; i++)
      fprintf(fp, "rss %.0f %s\n", row[Resident+i], points[i]);
    fprintf(fp, "cache_bytes %.0f\n", row[Cache]);
  }
  fprintf(fp, "OpenMX.Profile>\n");
}

/* The per-step listing is local to the host rank. Accumulate the same
   stages on every rank for the end-of-calculation report. */
void OpenMX_RecordDFT(int md, double elapsed, const double times[OPENMX_TIME_COUNT])
{
  const int report = MYID_MPI_COMM_WORLD==Host_ID && level_stdout>0;
  if (report){
    printf("\n*******************************************************\n");
    printf("           Computational times (s) at MD =%2d            \n", md);
    printf("*******************************************************\n\n");
    printf("  DFT in total      = %*.5f\n\n", StepWidth, elapsed);
  }

  for (int i=0; i<DFTCount; i++){
    const int stage = dft_rows[i];
    CompTime[stage] += times[stage];
    if (report && (stage!=StressStage || scf_stress_flag)){
      const char *label = stage==SolverStage ? "diagonalization" : names[stage];
      printf("  %-18s= %*.5f\n", label, StepWidth, times[stage]);
    }
  }
}

/* C pair layout for MPI_DOUBLE_INT. MINLOC and MAXLOC both select the
   lowest rank when multiple ranks report the same elapsed time. */
typedef struct {
  double seconds;
  int rank;
} StageTime;

static void write_row(FILE *stream, int stage, const StageTime *lo, const StageTime *hi)
{
  fprintf(stream, "   %-25s= %5d %*.3f      %5d %*.3f\n", names[stage],
          lo[stage].rank, TimeWidth, lo[stage].seconds,
          hi[stage].rank, TimeWidth, hi[stage].seconds);
}

static void write_table(FILE *stream, const StageTime *lo, const StageTime *hi)
{
  static const int overview[] = {TotalStage, 1, 2, 4, 20, 21, DFTStage};
  fprintf(stream, "\n***********************************************************\n"
                  "***********************************************************\n"
                  "               Computational Time (second)                 \n"
                  "***********************************************************\n"
                  "***********************************************************\n\n");
  if (stream!=stdout)
    fprintf(stream, "   Elapsed.Time.  %*.3f\n\n", TimeWidth, hi[TotalStage].seconds);
  fprintf(stream, "                               Min_ID   Min_Time       Max_ID   Max_Time\n");
  for (size_t i=0; i<sizeof(overview)/sizeof(overview[0]); i++)
    write_row(stream, overview[i], lo, hi);
  fprintf(stream, "\n*** In DFT ***\n\n");
  for (int i=0; i<DFTCount; i++){
    const int stage = dft_rows[i];
    if (stage!=StressStage || scf_stress_flag) write_row(stream, stage, lo, hi);
  }
  write_row(stream, OtherStage, lo, hi);
}

void Output_CompTime(void)
{
  StageTime local[ReportSize], lo[ReportSize], hi[ReportSize];
  int rank;
  MPI_Comm_rank(mpi_comm_level1, &rank);
  for (int stage=0; stage<OPENMX_TIME_COUNT; stage++){
    local[stage].seconds = CompTime[stage];
    local[stage].rank = rank;
  }

  /* Compute the remainder before reducing. Different stages can reach
     their maximum on different ranks. */
  double accounted = 0.0;
  for (int i=0; i<DFTCount; i++) accounted += CompTime[dft_rows[i]];
  local[OtherStage].seconds = CompTime[DFTStage] - accounted;
  local[OtherStage].rank = rank;

  MPI_Reduce(local, lo, ReportSize, MPI_DOUBLE_INT, MPI_MINLOC, Host_ID, mpi_comm_level1);
  MPI_Reduce(local, hi, ReportSize, MPI_DOUBLE_INT, MPI_MAXLOC, Host_ID, mpi_comm_level1);

  double *all = NULL;
  int ranks = 0;
  if (profiling){
    MPI_Comm_size(mpi_comm_level1, &ranks);
    if (rank==Host_ID){
      all = calloc((size_t)ranks, sizeof(sample));
      if (!all){
        fprintf(stderr, "Cannot allocate the rank profile.\n");
        MPI_Abort(mpi_comm_level1, EXIT_FAILURE);
        exit(EXIT_FAILURE);
      }
    }
    for (int i=0; i<ReportSize; i++) sample[i] = local[i].seconds;
    MPI_Gather(sample, SampleSize, MPI_DOUBLE, all, SampleSize, MPI_DOUBLE, Host_ID, mpi_comm_level1);
  }

  FILE *fp = NULL;
  if (rank==Host_ID){
    char path[2*YOUSO10 + sizeof(".CompTime")];
    snprintf(path, sizeof(path), "%s%s.CompTime", filepath, filename);
    fp = fopen(path, "w");
    if (fp){
      write_table(fp, lo, hi);
      if (all) write_profile(fp, all, ranks);
      if (MYID_MPI_COMM_WORLD==Host_ID && level_stdout>0) write_table(stdout, lo, hi);
    }
    else fprintf(stderr, "Could not save the CompTime file.\n");
  }
  free(all);
  if (fp && fclose(fp)) fprintf(stderr, "Cannot close the CompTime file.\n");
}
