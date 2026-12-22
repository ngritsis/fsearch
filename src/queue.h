#ifndef QUEUE_H
#define QUEUE_H

// Responsible for handling both ANSI and Unicode inputs
#include <tchar.h>

// Maximum paths residing in the queue structure for memory safety (512K)
#define QUEUE_CAPACITY 524288

// Array-based path circular queue structure
typedef struct
{
    TCHAR** paths;
    int front;
    int rear;
    int size;
    int capacity;
    // Total filename matches
    int matches;
} PATH_QUEUE;

// Initialize the queue structure
void init_queue(PATH_QUEUE* queue);

// Enqueue operation for the queue structure
int enqueue_path(PATH_QUEUE* queue, const TCHAR* path);

// Dequeue operation for the queue structure
TCHAR* dequeue_path(PATH_QUEUE* queue);

// Frees allocated memory for the queue struct
void delete_queue(PATH_QUEUE* queue);

// Checks if the queue struct is empty
int queue_is_empty(PATH_QUEUE queue);

#endif