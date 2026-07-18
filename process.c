#include "process.h"
#include <stdlib.h>
#include <string.h>

// Compares two processes by their PID for sorting
int compare_pid(const void *a, const void *b) {
    
    Process *p1 = *(Process **)a;
    Process *p2 = *(Process **)b;
    return strcmp(p1->pid, p2->pid);

}

// Reads process data from a file and returns an array of process structs
Process* read_processes(const char *filename, int *total_processes) {

    FILE *file = fopen(filename, "r");

    if (!file) {
        perror("Error opening file");
        exit(EXIT_FAILURE);
    }

    int capacity = 10; // Initial capacity
    Process *processes = malloc(capacity * sizeof(Process));
    *total_processes = 0;
    char line[2048]; // Buffer size

    while (fgets(line, sizeof(line), file)) {

        if (line[0] == '\n' || line[0] == '\r') continue;

        if (*total_processes >= capacity) {
            capacity *= 2;
            processes = realloc(processes, capacity * sizeof(Process));
        }

        Process *p = &processes[*total_processes];
        char *token = strtok(line, " \t\n\r");

        if (!token) continue;

        p->arrival_time = (uint32_t)atoi(token);
        token = strtok(NULL, " \t\n\r");

        if (!token) continue;

        strncpy(p->pid, token, 8); // Max PID length
        p->pid[8] = '\0'; 

        p->num_bursts = 0;
        while ((token = strtok(NULL, " \t\n\r")) != NULL && p->num_bursts < 127) { // Max of 127 bursts
            p->bursts[p->num_bursts++] = (uint32_t)atoi(token);
        }

        // Sets initial state for the process
        if (p->num_bursts > 0) {

            p->current_burst_index = 0;
            p->remaining_burst_time = p->bursts[0];
            p->state = STATE_READY;
            p->current_priority = 0;
            p->total_waiting_time = 0;
            p->turnaround_time = 0;
            p->remaining_quantum = 0;
            (*total_processes)++;

        }
    }

    fclose(file);
    return processes;
}
