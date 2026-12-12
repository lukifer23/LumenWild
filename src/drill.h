#pragma once
// A little geared motor. Only the mixer advances the rotor, load noise and
// release envelope. The game thread publishes level and load under SDL's lock.
static int motorLevel, motorLoad;
#ifdef LW_PAD_TEST
static unsigned motorSamples;
#endif
static int drill_sample(void) {
  static D rotor, brush=8311;
  static float power, rpm, friction;
  if (!motorLevel && power<.0001f) { power=rpm=0; return 0; }
#ifdef LW_PAD_TEST
  if (motorLevel) motorSamples++;
#endif
  power+=(motorLevel*.1f-power)*(motorLevel ? .004f : .0018f);
  float speed=motorLevel ? (motorLoad ? 1.f : 1.25f) : 0;
  rpm+=(speed-rpm)*(motorLevel ? .0025f : .0009f);
  brush=brush*1664525u+1013904223u;
  float noise=(int)(brush>>16)-32768;
  friction+=(noise-friction)*.33f;
  rotor+=(D)(rpm*(19680000.f+friction*24));
  float teeth=waveTable[(rotor*6)>>21];
  float body=waveTable[rotor>>21]+.4f*waveTable[(rotor*3)>>21];
  return (int)(power*(2100*body+1180*teeth+friction*(.16f+.12f*teeth)));
}
