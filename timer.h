#pragma once

#include <time.h>


typedef struct {
    struct timespec start, end;
    double elapsed;
    double remainder;
} Timer;

void initTimer(Timer* t);

void startTimer(Timer* timer);

void stopTimer(Timer* timer);

uint16_t getTicksElapsed(Timer* timer, double tick_dt);
