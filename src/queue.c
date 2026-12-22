#include "queue.h"
#include <stdio.h>
#include <stdlib.h>

static int queue_is_full(PATH_QUEUE queue)
{
    return (queue.size == queue.capacity);
}

static int queue_needs_to_circulate(PATH_QUEUE queue)
{
    return (queue.rear + 1 == queue.capacity);
}

int queue_is_empty(PATH_QUEUE queue)
{
    return (queue.size == 0);
}

void init_queue(PATH_QUEUE* queue)
{
    // Initialize parameters and allocate initial memory
    queue->front = 0;
    queue->rear = 0;
    queue->size = 0;
    queue->capacity = QUEUE_CAPACITY;
    queue->paths = (TCHAR**)malloc(sizeof(TCHAR*) * QUEUE_CAPACITY);
    if (queue->paths == NULL)
    {
        _tprintf(_T("Memory allocation failed\n"));
        exit(1);
    }

    queue->matches = 0;

    return;
}

int enqueue_path(PATH_QUEUE* queue, const TCHAR* path)
{
    // Check is queue is at full capacity
    if (queue_is_full(*queue))
    {
        _tprintf(_T("Program capacity has reached it's limit\n\n"));
        _tprintf(_T("%d results found\n"), queue->matches);
        delete_queue(queue);
        exit(1);
    }   

    // Store the path the program is parsing at the current rear position
    queue->paths[queue->rear] = _tcsdup(path);
    if (queue->paths[queue->rear] == NULL)
    {
        _tprintf(_T("Path duplication failed\n"));
        return 0;
    }

    if (!queue_needs_to_circulate(*queue))
    {
        // Increment rear index
        queue->rear++;
    }
    else
    {   // Circulate
        queue->rear = 0;
    }

    // Increment size
    queue->size++;

    return 1;
}

TCHAR* dequeue_path(PATH_QUEUE* queue)
{
    if (queue_is_empty(*queue))
    {
        return NULL;
    }

    // Get front element (caller function must free it)
    TCHAR* dequeued = queue->paths[queue->front];

    // Clear the queue slot
    queue->paths[queue->front] = NULL;

    // Increment front index only if the queue doesn't need to circlulate
    if (queue->front + 1 == queue->capacity) 
    {
        queue->front = 0;
    } 
    else 
    {
        queue->front++;
    }

    // Reduce size
    queue->size--;

    return dequeued;
}

void delete_queue(PATH_QUEUE* queue)
{
    if (queue->paths != NULL)
    {
        for (int i = 0; i < queue->capacity; i++)
        {
            free(queue->paths[i]);
        }

        free(queue->paths);
        // Make the pointer null for safety
        queue->paths = NULL;
    }

    queue->front = 0;
    queue->rear = 0;
    queue->size = 0;
    queue->capacity = 0;

    return;
}