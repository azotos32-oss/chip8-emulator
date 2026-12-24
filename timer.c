#include <stdint-gcc.h>
#include <math.h>
#include "timer.h"

#define TICK_DT (1.0/60.0)


void initTimer(Timer* t){
    t->elapsed = 0;
    t->remainder = 0;
}


void startTimer(Timer* timer){
    timespec_get(&timer->start, TIME_UTC);
}

void stopTimer(Timer* timer){
    timespec_get(&timer->end, TIME_UTC);
}

uint16_t getTicksElapsed(Timer* timer, double tick_dt)
{
    double seconds = (double)(timer->end.tv_sec - timer->start.tv_sec);

    double nanoseconds = (double)(timer->end.tv_nsec - timer->start.tv_nsec) / 1000000000.0;
    
    double elapsed = seconds + nanoseconds + timer->remainder;

    uint16_t ticks = elapsed / tick_dt;

    timer->remainder = fmod(elapsed, tick_dt);

    return ticks;
}