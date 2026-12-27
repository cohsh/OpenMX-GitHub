#ifndef OPENMX_MD_SCHEDULE_H
#define OPENMX_MD_SCHEDULE_H

#include <limits.h>
#include <math.h>
#include <stdio.h>

/* Row zero holds the initial value. Velocity scaling adds an interval
   and a mixing fraction to each temperature row. */
static inline int MD_ReadSchedule(FILE *fp, double rows[][3], int capacity,
                                  int through, int *interval, double *fraction)
{
  double count;
  if (!fp || fscanf(fp, "%lf", &count)!=1 || !isfinite(count)
      || count<1 || count>=capacity || count!=floor(count)) return 0;

  rows[0][1] = 0.0;
  for (int i=1; i<=(int)count; i++){
    double step, value;
    if (fscanf(fp, "%lf", &step)!=1 || !isfinite(step) || step<0 || step>INT_MAX
        || step!=floor(step) || (i>1 && step<=rows[i-1][1])) return 0;
    if (interval){
      double period;
      if (fscanf(fp, "%lf%lf%lf", &period, &value, &fraction[i])!=3
          || !isfinite(fraction[i]) || !isfinite(period) || period<1
          || period>INT_MAX || period!=floor(period)) return 0;
      interval[i] = (int)period;
    }
    else if (fscanf(fp, "%lf", &value)!=1) return 0;
    if (!isfinite(value)) return 0;
    rows[i][1] = step;
    rows[i][2] = value;
  }
  rows[0][2] = rows[1][2];
  return rows[(int)count][1]>=through ? (int)count : 0;
}

/* Return the active row, or zero outside the schedule. */
static inline int MD_ScheduleValue(const double rows[][3], int count, int step, double *value)
{
  if (step<1) return 0;
  for (int i=1; i<=count; i++){
    if (step<=rows[i][1]){
      double x = (step-rows[i-1][1])/(rows[i][1]-rows[i-1][1]);
      *value = rows[i-1][2] + (rows[i][2]-rows[i-1][2])*x;
      return i;
    }
  }
  return 0;
}

#endif
