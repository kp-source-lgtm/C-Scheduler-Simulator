#include "scheduler.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Manages process state transitions.
static void run_process(Process **current_running, Queue *ready_queues, int num_levels, uint32_t tick, int *finished_count) {
    
    if (*current_running == NULL) return;

    Process *p = *current_running;
    int quantum_exhausted = (p->remaining_quantum == 0);
    int old_level = p->current_priority;

    // Checks if the current CPU burst is finished
    if (p->remaining_burst_time == 0) {

        // If the burst finishes when quantum expires, the process is still demoted
        if (quantum_exhausted) {
            if (p->current_priority < num_levels - 1) {
                p->current_priority++;
            }
        }

        // Check if curr burst was the final burst for the process
        if (p->current_burst_index >= p->num_bursts - 1) {
            p->state = STATE_FINISHED;
            p->turnaround_time = tick - p->arrival_time;
            
            uint32_t total_burst_time = 0;
            for (int i = 0; i < p->num_bursts; i++) {
                total_burst_time += p->bursts[i];
            }
            p->total_waiting_time = p->turnaround_time - total_burst_time;
            
            printf("%u,FINISHED,process=%s\n", tick, p->pid);
            (*finished_count)++;

        } else {
            // Process moves to blocked state for I/O 
            p->state = STATE_BLOCKED;
            p->current_burst_index++;
            p->remaining_burst_time = p->bursts[p->current_burst_index];
            printf("%u,BLOCKED,process=%s\n", tick, p->pid);
        }
        
        *current_running = NULL;

    } else if (quantum_exhausted) {
        if (p->current_priority < num_levels - 1) {
            p->current_priority++;
        }

        p->state = STATE_READY;

        printf("%u,PREEMPTED,process=%s,queue=%d,remaining-quantum=0,reason=quantum\n", 
               tick, p->pid, old_level);
        
        enqueue(&ready_queues[p->current_priority], p); 
        *current_running = NULL;
    }
}

// Handles processes that finished their I/O bursts
static void resolve_io_completions(Process *processes, int total_processes, Queue *ready_queues, uint32_t tick, Process ***unblocked_buffers) {

    int counts[MAX_LEVELS] = {0};

    for (int i = 0; i < total_processes; i++) {

        if (processes[i].state == STATE_BLOCKED && processes[i].remaining_burst_time == 0) {
            
            processes[i].state = STATE_READY;
            processes[i].current_burst_index++;
            processes[i].remaining_burst_time = processes[i].bursts[processes[i].current_burst_index];
            processes[i].remaining_quantum = 0;
            
            int q_level = processes[i].current_priority;
            unblocked_buffers[q_level][counts[q_level]++] = &processes[i];
        }
    }

    for (int i = 0; i < MAX_LEVELS; i++) {

        if (counts[i] > 0) {

            qsort(unblocked_buffers[i], counts[i], sizeof(Process *), compare_pid);
            printf("%u,UNBLOCKED,queue=%d,processes=", tick, i);

            for (int j = 0; j < counts[i]; j++) {
                enqueue(&ready_queues[i], unblocked_buffers[i][j]);
                printf("%s%s", unblocked_buffers[i][j]->pid, j == counts[i] - 1 ? "" : ",");
            }

            printf("\n");
        }
    }
}

// Adds new processes to the highest priority queue.
static void add_new_arrivals(Process *processes, int total_processes, Queue *ready_queues, uint32_t tick, Process **arrival_buffer) {

    int count = 0;
    for (int i = 0; i < total_processes; i++) {

        if (processes[i].arrival_time == tick) {

            arrival_buffer[count++] = &processes[i];

        }
    }
    
    if (count > 0) {
        qsort(arrival_buffer, count, sizeof(Process *), compare_pid);
        for (int i = 0; i < count; i++) {

            arrival_buffer[i]->state = STATE_READY;
            arrival_buffer[i]->current_priority = 0; 
            enqueue(&ready_queues[0], arrival_buffer[i]);

        }
    }
}

// Periodically moves all processes to the highest priority queue.
static void apply_priority_boost(Process *processes, int total_processes, Queue *ready_queues, int num_levels, uint32_t tick, int boost_interval, Process **current_running, Process **boost_buffer) {


    if (boost_interval <= 0 || tick == 0 || tick % boost_interval != 0) return;

    printf("%u,BOOST\n", tick);

    if (*current_running != NULL) {

        Process *p = *current_running;
        printf("%u,PREEMPTED,process=%s,queue=%d,remaining-quantum=%u,reason=boosting\n",
               tick, p->pid, p->current_priority, p->remaining_quantum);

        p->state = STATE_READY;
        p->remaining_quantum = 0;
        *current_running = NULL;

    }

    for (int i = 0; i < num_levels; i++) {

        while (!is_empty(&ready_queues[i])) {

            dequeue(&ready_queues[i]);

        }
    }

    int count = 0;

    for (int i = 0; i < total_processes; i++) {

        if (processes[i].state == STATE_READY) {

            boost_buffer[count++] = &processes[i];

        } else if (processes[i].state == STATE_BLOCKED) {

            processes[i].current_priority = 0;

        }
    }

    if (count > 0) {

        qsort(boost_buffer, count, sizeof(Process *), compare_pid);

        for (int i = 0; i < count; i++) {

            boost_buffer[i]->current_priority = 0;
            boost_buffer[i]->remaining_quantum = 0;
            enqueue(&ready_queues[0], boost_buffer[i]);

        }
    }
}

// Selects the next process to run, also handles preemption
static void get_next_process(Process **current_running, Queue *ready_queues, int num_levels, uint32_t *quantums, uint32_t tick) {

    // Curr running process is preempted if a higher priority process becomes ready
    if (*current_running != NULL) {

        int higher_priority_ready = 0;

        for (int i = 0; i < (*current_running)->current_priority; i++) {

            if (!is_empty(&ready_queues[i])) {

                higher_priority_ready = 1;
                break;

            }
        }
        
        if (higher_priority_ready) {

            (*current_running)->state = STATE_READY;
            printf("%u,PREEMPTED,process=%s,queue=%d,remaining-quantum=%u,reason=priority\n",
                   tick, (*current_running)->pid, (*current_running)->current_priority, (*current_running)->remaining_quantum);
            
            enqueue(&ready_queues[(*current_running)->current_priority], *current_running);
            *current_running = NULL; 

        }
    }

    // If no process is running, select the highest priority ready process
    if (*current_running == NULL) {
        
        for (int i = 0; i < num_levels; i++) {

            if (!is_empty(&ready_queues[i])) {

                *current_running = dequeue(&ready_queues[i]);
                (*current_running)->state = STATE_RUNNING;
                
                // Assigns a new quantum if the process has no remaining quantum
                if ((*current_running)->remaining_quantum == 0) {

                    (*current_running)->remaining_quantum = quantums[i];

                }
                
                printf("%u,RUNNING,process=%s,queue=%d,remaining-cpu=%u,remaining-quantum=%u\n",
                       tick, (*current_running)->pid, (*current_running)->current_priority, 
                       (*current_running)->remaining_burst_time, (*current_running)->remaining_quantum);
                break;
            }
        }
    }
}

// Executes one tick of the simulation

static void execute_tick(Process *current_running, Process *processes, int total_processes) {

    if (current_running != NULL) {

        current_running->remaining_burst_time--;
        current_running->remaining_quantum--;

    }
    
    for (int i = 0; i < total_processes; i++) {

        if (processes[i].state == STATE_BLOCKED) {

            processes[i].remaining_burst_time--;
        }
    }
}

// Outputs performance metrics.

static void get_performance_metrics(Process *processes, int total_processes) {

    if (total_processes <= 0) return;

    uint32_t sum_turnaround = 0;
    uint32_t sum_waiting = 0;
    uint32_t max_waiting = 0;

    for (int i = 0; i < total_processes; i++) {

        sum_turnaround += processes[i].turnaround_time;
        sum_waiting += processes[i].total_waiting_time;

        if (processes[i].total_waiting_time > max_waiting) {

            max_waiting = processes[i].total_waiting_time;

        }
    }

    // Calculate averages
    uint32_t avg_turnaround = (sum_turnaround + total_processes - 1) / total_processes;
    uint32_t avg_waiting = (sum_waiting + total_processes - 1) / total_processes;

    printf("Average turnaround time %u\n", avg_turnaround);
    printf("Average waiting time %u\n", avg_waiting);
    printf("Maximum waiting time %u\n", max_waiting);
}

// Main simulation loop
void run_simulation(Process *processes, int total_processes, int num_levels, uint32_t *quantums, int boost_interval) {

    uint32_t tick = 0;
    Queue ready_queues[MAX_LEVELS];

    // Initialize the ready queues
    for (int i = 0; i < MAX_LEVELS; i++) {

        ready_queues[i].head = NULL;
        ready_queues[i].tail = NULL;

    }
    
    Process *current_running = NULL;
    int finished_count = 0;

    // Allocate memory for buffers
    Process **arrival_buffer = malloc(total_processes * sizeof(Process *));
    Process **boost_buffer = malloc(total_processes * sizeof(Process *));
    Process **unblocked_buffers[MAX_LEVELS];
    for (int i = 0; i < MAX_LEVELS; i++) {

        unblocked_buffers[i] = malloc(total_processes * sizeof(Process *));

    }

    while (finished_count < total_processes) {

        run_process(&current_running, ready_queues, num_levels, tick, &finished_count);
        resolve_io_completions(processes, total_processes, ready_queues, tick, unblocked_buffers);
        add_new_arrivals(processes, total_processes, ready_queues, tick, arrival_buffer);
        apply_priority_boost(processes, total_processes, ready_queues, num_levels, tick, boost_interval, &current_running, boost_buffer);

        get_next_process(&current_running, ready_queues, num_levels, quantums, tick);
        execute_tick(current_running, processes, total_processes);
        
        if (finished_count < total_processes) {
            tick++;
        }
    }

    get_performance_metrics(processes, total_processes);

    free(arrival_buffer);
    free(boost_buffer);
    for (int i = 0; i < MAX_LEVELS; i++) {

        free(unblocked_buffers[i]);

    }
}
