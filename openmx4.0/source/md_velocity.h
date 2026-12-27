#ifndef OPENMX_MD_VELOCITY_H
#define OPENMX_MD_VELOCITY_H

/* Match the conversion used by the OpenMX 4.0 velocity records. */
#define MD_METERS_PER_SECOND_TO_AU (0.4571028*0.000001)

static inline int MD_HasVelocity(int mode)
{
  return mode==1 || mode==2 || mode==9 || mode==11 || mode==14 || mode==15
         || (27<=mode && mode<=30);
}

static inline void MD_VelocityInMeters(const double *atom, int previous, double v[3])
{
  int start = previous ? 27 : 24;
  for (int axis=0; axis<3; axis++)
    v[axis] = atom[start+axis]/MD_METERS_PER_SECOND_TO_AU;
}

#endif
