#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "process.h"
#include "queue.h"

#define MAX_LEVELS 5 // Maximum number of priority levels

void run_simulation(Process *processes, int total_processes, int num_levels, uint32_t *quantums, int boost_interval);

#endif
