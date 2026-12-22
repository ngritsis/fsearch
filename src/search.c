#include "search.h"
#include <stdio.h>
#include <stdlib.h>
#include <windows.h>
// Handles wildcards
#include <shlwapi.h>

// Checks if the filename we're looking for is the same as the current filename
static int check_for_match(const TCHAR* requested_fname, const TCHAR* current_fname, const TCHAR* dir)
{
    // Check for both case insensitive matches and wildcard patterns
    if (PathMatchSpec(current_fname, requested_fname))
    {
        _tprintf(_T("%s found in %s\n"), current_fname, dir);
        return 1;
    }

    return 0;
}

void parse_dir(PATH_QUEUE* queue, const TCHAR* dir, const TCHAR* filename)
{
    // Build necessary wildcard for FindFirstFileEx
    TCHAR pattern[MAX_PATH];

    // Check if the path has become too long for the buffer
    if (_stprintf_s(pattern, MAX_PATH, _T("%s\\*"), dir) < 0)
    {
        _tprintf(_T("Path too long, skipping: %s\n"), dir);
        // Skip parse_dir for this directory
        return;
    }
    
    // Windows struct to store search data
    WIN32_FIND_DATA data;

    // Create handle to the front entry of the directory (the directory itself)
    // Returns only basic info and reads 64KB chunks
    HANDLE enum_handle = FindFirstFileEx(pattern, FindExInfoBasic,
                                        &data, FindExSearchNameMatch,
                                        NULL, FIND_FIRST_EX_LARGE_FETCH);
    if (enum_handle == INVALID_HANDLE_VALUE)
    {
        DWORD error = GetLastError();
        if (error != ERROR_ACCESS_DENIED)
        {
            _tprintf(_T("Cannot obtain enumeration handle (error %lu), skipping: %s\n"), error, dir);
        }
        return;
    }

    // Parse the directory
    do
    {
        // Skip "." and ".." that are located in every directory
        if (_tcsicmp(data.cFileName, _T(".")) == 0 || _tcsicmp(data.cFileName, _T("..")) == 0)
        {
            continue;
        }

        // Compare each filename and update matches if the program is on a file
        if (check_for_match(filename, data.cFileName, dir))
        {
            queue->matches++;
        }

        // If the program is on a directory 
        // Or if it hit a reparse point (useless redirect that interrupts path parsing)
        if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY &&
            !(data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
        {
            // Build sub-directory path
            TCHAR sub_dir[MAX_PATH];

            // Check if the path has become too long for the buffer
            if (_stprintf_s(sub_dir, MAX_PATH, _T("%s\\%s"), dir, data.cFileName) < 0)
            {
                _tprintf(_T("Path too long, skipping: %s\\%s\n"), dir, data.cFileName);
                // skip just this one entry, keep processing the rest of the directory
                continue;
            }

            // Enqueue the path to queue for later traversal
            enqueue_path(queue, sub_dir);
        }
    }
    while (FindNextFile(enum_handle, &data));

    // Close enumeration handle
    if (!FindClose(enum_handle))
    {
        _tprintf(_T("Failed to close the enumeration handle"));
    }

    return;
}

void parse_queue(PATH_QUEUE* queue, const TCHAR* start_dir, const TCHAR* filename)
{
    // Enqueue the starting directory into the queue
    if (!enqueue_path(queue, start_dir))
    {
        _tprintf(_T("Failed to enqueue starting directory to the queue\n"));
        exit(1);
    }

    TCHAR* current_dir = NULL;

    // Loop through the queue until it's empty and call parse_dir()
    while (!queue_is_empty(*queue))
    {
        current_dir = dequeue_path(queue);
        if (current_dir  == NULL)
        {
            continue;
        }

        parse_dir(queue, current_dir, filename);

        // Caller of dequeue_path() must free the return pointer
        free(current_dir);
        current_dir = NULL;
    }

    return;
}