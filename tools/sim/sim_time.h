#pragma once
// The real headers first, or their own declarations would be renamed as well.
#undef time
#undef gettimeofday
#include <sys/time.h>
#include <time.h>
#include "Arduino.h"
time_t simTime(time_t *);
int simGettimeofday(timeval *, void *);
#define time simTime
#define gettimeofday simGettimeofday
