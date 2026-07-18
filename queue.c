#include "queue.h"
#include <stdlib.h>
#include <stdio.h>

// Adds a process to the tail of the queue
void enqueue(Queue *q, Process *p) {

    Node *new_node = (Node*)malloc(sizeof(Node));
    if (!new_node) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
    }
    new_node->process = p;
    new_node->next = NULL;

    if (q->tail == NULL) {
        q->head = new_node;
        q->tail = new_node;
    } else {
        q->tail->next = new_node;
        q->tail = new_node;
    }

}


// Removes and returns the process from the head of the queue
Process* dequeue(Queue *q) {

    if (is_empty(q)) {
        return NULL;
    }
    
    Node *temp = q->head;
    Process *p = temp->process;
    q->head = q->head->next;
    
    if (q->head == NULL) {
        q->tail = NULL;
    }
    
    free(temp);
    return p;
}


// Returns the process at the head of the queue without removing it
Process* peek(Queue *q) {

    if (is_empty(q)) {
        return NULL;
    }
    return q->head->process;
}


// Returns true if the queue is empty
int is_empty(Queue *q) {
    
    return q->head == NULL;
}
