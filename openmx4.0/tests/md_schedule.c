/* Independent boundary and interpolation checks for MD controls. */
#define _POSIX_C_SOURCE 200809L
#include <string.h>
#include "../source/md_schedule.h"
#include "../source/md_velocity.h"

static double table[4][3];
static int interval[4];
static double fraction[4];

static int read_table(const char *text, int final, int scaling)
{
  FILE *fp = fmemopen((void *)text, strlen(text), "r");
  if (!fp) return -1;
  int rows = MD_ReadSchedule(fp, table, sizeof(table)/sizeof(table[0]), final,
                             scaling ? interval : NULL, scaling ? fraction : NULL);
  fclose(fp);
  return rows;
}

int main(void)
{
  if (read_table("3\n2 -1\n6 3\n8 1\n", 8, 0)!=3) return 1;
  double value, expected[] = {0, -1, -1, 0, 1, 2, 3, 2, 1};
  for (int i=1; i<=8; i++){
    if (!MD_ScheduleValue(table, 3, i, &value) || value!=expected[i]) return 1;
  }
  if (MD_ScheduleValue(table, 3, 0, &value) || MD_ScheduleValue(table, 3, 9, &value))
    return 1;

  if (read_table("1\n500 10 1000.0 0.5\n", 500, 1)!=1 || interval[1]!=10
      || fraction[1]!=0.5 || !MD_ScheduleValue(table, 1, 1, &value) || value!=1000.0)
    return 1;

  const char *invalid[] = {"0", "4", "1 2", "1 8 nan", "2 8 1 8 2",
                           "1 7 1", "1 8.5 1", "1 1e20 1", "2 10 1 9 2"};
  for (size_t i=0; i<sizeof(invalid)/sizeof(invalid[0]); i++){
    if (read_table(invalid[i], 8, 0)!=0) return 1;
  }
  if (read_table("1 8 0 300.0 0.5", 8, 1)!=0) return 1;
  double atom[30] = {0.0}, velocity[3];
  atom[24] = 4.571028e-5;
  atom[29] = -9.142056e-5;
  for (int mode=27; mode<=30; mode++) if (!MD_HasVelocity(mode)) return 1;
  if (MD_HasVelocity(0) || MD_HasVelocity(3)) return 1;
  MD_VelocityInMeters(atom, 0, velocity);
  if (fabs(velocity[0]-100.0)>1e-12 || velocity[2]!=0.0) return 1;
  MD_VelocityInMeters(atom, 1, velocity);
  if (fabs(velocity[2]+200.0)>1e-12 || velocity[0]!=0.0) return 1;
  puts("MD schedule and velocity checks passed");
  return 0;
}
