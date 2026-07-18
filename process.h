#ifndef PROCESS_H
#define PROCESS_H

#include <stdint.h>
#include <stdio.h>

// Defines the process states

typedef enum {
    STATE_READY,
    STATE_RUNNING,
    STATE_BLOCKED,
    STATE_FINISHED
} ProcessState;

// Defines a process struct

typedef struct {
    char pid[9]; // Maximum length 8 + 1 for null terminator
    uint32_t arrival_time;
    uint32_t bursts[127]; // Max 127 bursts
    int num_bursts;
    int current_burst_index;
    uint32_t remaining_burst_time;
    ProcessState state;
    int current_priority;
    uint32_t remaining_quantum;
    uint32_t total_waiting_time;
    uint32_t turnaround_time;
} Process;

int compare_pid(const void *a, const void *b);
Process* read_processes(const char *filename, int *total_processes);

#endif
