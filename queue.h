#ifndef QUEUE_H
#define QUEUE_H

#include "process.h"

// Defines a node in the queue

typedef struct Node {
    Process *process;
    struct Node *next;
} Node;

// Defines the queue

typedef struct {
    Node *head;
    Node *tail;
} Queue;

void enqueue(Queue *q, Process *p);

Process* dequeue(Queue *q);

Process* peek(Queue *q);

int is_empty(Queue *q);

#endif
