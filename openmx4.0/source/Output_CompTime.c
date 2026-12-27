/**********************************************************************
  Output_CompTime.c:

     Report per-stage elapsed times for one calculation.

  Log of Output_CompTime.c:

     22/Nov/2001  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <string.h>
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

void OpenMX_ResetTimes(void)
{
  memset(CompTime, 0, sizeof(CompTime));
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

  FILE *fp = NULL;
  if (rank==Host_ID){
    char path[2*YOUSO10 + sizeof(".CompTime")];
    snprintf(path, sizeof(path), "%s%s.CompTime", filepath, filename);
    fp = fopen(path, "w");
    if (fp){
      write_table(fp, lo, hi);
      if (MYID_MPI_COMM_WORLD==Host_ID && level_stdout>0) write_table(stdout, lo, hi);
    }
    else fprintf(stderr, "Could not save the CompTime file.\n");
  }
  if (fp) fclose(fp);
}
