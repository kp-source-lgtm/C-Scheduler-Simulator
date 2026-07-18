#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include "queue.h"
#include "process.h"
#include "scheduler.h"

#define MAX_LEVELS 5 


// Parses arguments and starts the simulation
int main(int argc, char *argv[]) {

    int opt;
    char *filename = NULL;
    int num_levels = 0;
    uint32_t quantums[MAX_LEVELS] = {0};
    int boost_interval = -1;

    while ((opt = getopt(argc, argv, "f:n:q:b:")) != -1) {
        switch (opt) {
            case 'f':
                filename = optarg;
                break;
            case 'n':
                num_levels = atoi(optarg);
                break;
            case 'q': {
                char *token = strtok(optarg, ",");
                int i = 0;
                while (token != NULL && i < MAX_LEVELS) {
                    quantums[i] = (uint32_t)atoi(token);
                    token = strtok(NULL, ",");
                    i++;
                }
                break;
            }
            case 'b':
                boost_interval = atoi(optarg);
                break;
            default:
                exit(EXIT_FAILURE);
        }
    }

    // Checks for valid arguments
    if (!filename || num_levels <= 0 || num_levels > MAX_LEVELS) {
        fprintf(stderr, "Invalid arguments.\n");
        exit(EXIT_FAILURE);
    }

    (void)boost_interval;

    int total_processes = 0;
    Process *processes = read_processes(filename, &total_processes);
    run_simulation(processes, total_processes, num_levels, quantums, boost_interval);
    free(processes);

    return 0;
}
