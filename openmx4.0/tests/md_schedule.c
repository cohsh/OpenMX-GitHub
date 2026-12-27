/* Independent boundary and interpolation checks for MD controls. */
#define _POSIX_C_SOURCE 200809L
#include <string.h>
#include "../source/md_schedule.h"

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
  puts("MD schedule checks passed");
  return 0;
}
