#ifndef SEARCH_H
#define SEARCH_H

#include <tchar.h>
#include "queue.h"

// Checks for filename match in a specific directory
void parse_dir(PATH_QUEUE* queue, const TCHAR* dir, const TCHAR* filename);

 // Parses the directories stored in the queue
void parse_queue(PATH_QUEUE* queue, const TCHAR* start_dir, const TCHAR* filename);

#endif