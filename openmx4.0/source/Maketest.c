/**********************************************************************
  Maketest.c:

     Maketest.c is a subroutine to generate *.out files which will be
     used to check whether OpenMX runs normally on many platforms or not.

  Log of Maketest.c:

     25/Oct/2004  Released by T.Ozaki

***********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "openmx_common.h"
#include "openmx_run.h"

void Maketest(char *mode, int argc, char *argv[])
{
  OpenMX_RunSuite(mode, argc, argv, 1);
}

/* Publish a complete output in the reference directory only on request. */
int OpenMX_SaveReference(const char *source, const char *target)
{
  char temporary[2*YOUSO10 + 32];
  unsigned char buffer[BUFSIZ];
  size_t n;
  int fd, ok;
  FILE *in, *out;

  int length = snprintf(temporary, sizeof(temporary), "%s.XXXXXX", target);
  if (length<0 || (size_t)length>=sizeof(temporary)) return 0;

  in = fopen(source, "rb");
  if (!in) return 0;
  fd = mkstemp(temporary);
  if (fd < 0){
    fclose(in);
    return 0;
  }
  out = fdopen(fd, "wb");
  if (!out){
    close(fd);
    remove(temporary);
    fclose(in);
    return 0;
  }

  while ((n = fread(buffer, 1, sizeof(buffer), in)) != 0){
    if (fwrite(buffer, 1, n, out) != n) break;
  }
  ok = !n && !ferror(in);
  if (fclose(in)) ok = 0;
  if (fclose(out)) ok = 0;
  if (ok && rename(temporary, target)==0) return 1;
  remove(temporary);
  return 0;
}
