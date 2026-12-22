#ifndef WILDCARD_H
#define WILDCARD_H

// Responsible for handling both ANSI and Unicode inputs
#include <tchar.h>

// Checks if the filename provided has wildcards
int contains_wildcard(const TCHAR* filename);

// Handles \" at the end of a directory argument in the termninal
void handle_escape_char(TCHAR** dir);

#endif 