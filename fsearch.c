// Program should run in Windows command prompt or powershell with admin rights 
// Input filename for search and starting directory path in that order
// Each input should be wrapped in "" in the command line
// Will NOT work if requested folder is IN any archive files (.zip, .rar etc)
// Otherwise it's a case insensitive search that supports Unicode characters and wildcards

// Declare Unicode characters for Windows API and for C
#define UNICODE
#define _UNICODE

#include <stdio.h>
// Windows API collection
#include <windows.h>

#include <stdlib.h>
#include <string.h>
// Responsible for handling both ANSI and Unicode inputs
#include <tchar.h>
// Handles wildcards
#include <shlwapi.h> 
// Handles Unicode characters not being printed correctly in the terminal
#include <fcntl.h>
#include <io.h>  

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

// Checks if the queue struct is full
int queue_is_full(PATH_QUEUE queue);

// Detects if the next enqueue needs to happen at the front of the queue
int queue_needs_to_circulate(PATH_QUEUE queue);

// Checks if the queue struct is empty
int queue_is_empty(PATH_QUEUE queue);

// Handles user input and program flow
void handle_program_flow(PATH_QUEUE* queue, int argc, TCHAR* argv[]);

// Checks if an argument given by the user is a valid path
int is_path(const TCHAR* argument);

// Checks if the filename provided has wildcards
int contains_wildcard(const TCHAR* filename);

// Handles \" at the end of a directory argument in the termninal
void handle_escape_char(TCHAR** dir);

// Gives a handle to the process token that is read only
void open_process_token(HANDLE* token);

// Checks for token elevation (admin rigths)
void check_token_elevation(HANDLE* token);

// Deals with the process token given to the program by the kernel
void process_token(void);

// Retrieves the current working directory
void get_current_dir(TCHAR* buffer);

// Checks if the filename we're looking for is the same as the current filename
int check_for_match(const TCHAR* requested_fname, const TCHAR* current_fname, const TCHAR* dir);

// Checks for filename match in a specific directory
void parse_dir(PATH_QUEUE* queue, const TCHAR* dir, const TCHAR* filename);

 // Parses the directories stored in the queue
void parse_queue(PATH_QUEUE* queue, const TCHAR* start_dir, const TCHAR* filename);

int _tmain(int argc, TCHAR* argv[])
{
    // Handle console output for greek or other exotic strings
    DWORD type = GetFileType(GetStdHandle(STD_OUTPUT_HANDLE));
    if (type == FILE_TYPE_CHAR)
    {
        // real console: use UTF-16 mode
        _setmode(_fileno(stdout), _O_U16TEXT);
    }
    // else: stdout is redirected to a file/pipe no need for UTF-16

    // Process token handle
    process_token();

    // Initialise path queue
    PATH_QUEUE queue;
    init_queue(&queue);

    // User input check and program trail handler
    handle_program_flow(&queue, argc, argv);

    // Show the user the number of results
    _tprintf(_T("\nDone\n%d results were found\n"), queue.matches);

    delete_queue(&queue);

    return 0;
}

int queue_is_full(PATH_QUEUE queue)
{
    return (queue.size == queue.capacity);
}

int queue_needs_to_circulate(PATH_QUEUE queue)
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
    }

    queue->front = 0;
    queue->rear = 0;
    queue->size = 0;
    queue->capacity = 0;

    return;
}

void handle_program_flow(PATH_QUEUE* queue, int argc, TCHAR* argv[])
{
    if (argc < 2)
    {
        _tprintf(_T("No filename given\n"));
        exit(1);
    }

    if (argc > 3)
    {
        _tprintf(_T("Only one filename with one starting directory can be searched at a time\n"));
        exit(1);
    }

    const TCHAR* filename = argv[1];

    int wildcard = 0;

    // Check if it is a wildcard pattern for personalized output message
    if (contains_wildcard(filename))
    {
       wildcard = 1;
    }

    if (argc == 2)
    {
        // Code will run on current directory
        TCHAR current_dir[MAX_PATH];
        // Retrieve current directory
        get_current_dir(current_dir);

        if (wildcard)
        {
            _tprintf(_T("Searching in current directory for the wildcard pattern: %s\n\n"), filename);
        }
        else
        {
            _tprintf(_T("Searching in current directory for the file: %s\n\n"), filename);
        }

        parse_queue(queue, current_dir, filename);
    }
    // argc == 3
    else
    {
        // Starting directory for the search has been given
        TCHAR* dir = argv[2];
        // Handle escape character accidentally inputed in the terminal
        handle_escape_char(&dir);

        if (!is_path(dir))
        {
            _tprintf(_T("'%s' is not a valid directory\n"), dir);
            exit(1);
        }

        if (wildcard)
        {
            _tprintf(_T("Searching for wildcard pattern %s with starting directory: %s\n\n"), filename, dir);
        }
        else
        {
            _tprintf(_T("Searching for the file %s with starting directory: %s\n\n"), filename, dir);
        }
        
        parse_queue(queue, dir, filename);
    }

    return;
}

int is_path(const TCHAR* argument)
{
    DWORD attribute = GetFileAttributes(argument);
    if (attribute == INVALID_FILE_ATTRIBUTES)
    {
        // Argument is not a path or doesn't exist
        return 0;
    }

    return 1;
}

int contains_wildcard(const TCHAR* filename)
{
    if (filename == NULL)
    {
        return 0;
    }

    if (_tcschr(filename, _T('*')) != NULL || _tcschr(filename, _T('?')) != NULL)
    {
        return 1;
    }

    return 0;
}

void open_process_token(HANDLE* token)
{   
    if (!OpenProcessToken(GetCurrentProcess(), 
                        TOKEN_QUERY, token))
    {
        _tprintf(_T("Cannot gain access to the process token\n"));
        exit(1);
    }   

    return;
}

void check_token_elevation(HANDLE* token)
{
    // Buffer for token info
    TOKEN_ELEVATION elevation;
    // Double word (32 bits)
    DWORD size;

    if (!GetTokenInformation(*token, TokenElevation, &elevation, sizeof(elevation), &size))
    {
       _tprintf(_T("Cannot get token information\n"));
        CloseHandle(*token);
        exit(1);
    }

    if (!elevation.TokenIsElevated)
    {
        _tprintf(_T("Please reopen the windows command prompt or powershell as an administrator\n"));
        CloseHandle(*token);
        exit(1);
    }

    return;
}

void process_token(void)
{
    HANDLE token = NULL;
    open_process_token(&token);
    check_token_elevation(&token);
    CloseHandle(token);

    return;
}

void get_current_dir(TCHAR* buffer)
{
    // Length of bytes without the null terminator written in the buffer 
    DWORD length = GetCurrentDirectory(MAX_PATH, buffer);

    // Check if the current directory has been retrieved
    if (length == 0)
    {
        _tprintf(_T("Failed to retrieve current working directory\n"));
        exit(1);
    }

    return;
}

int check_for_match(const TCHAR* requested_fname, const TCHAR* current_fname, const TCHAR* dir)
{
    // Check for both case insensitive matches and wildcard patterns
    if (PathMatchSpec(current_fname, requested_fname))
    {
        _tprintf(_T("%s found in %s\n"), current_fname, dir);
        return 1;
    }

    return 0;
}

void handle_escape_char(TCHAR** dir)
{
    if (dir == NULL || *dir == NULL) 
    {
        return;
    }

    size_t len = _tcslen(*dir);

    // If the starting directory is written in the form "*\" handle the escape character \"
    if (len > 0 && (*dir)[len - 1] == _T('\"'))
    {
        (*dir)[len - 1] = _T('\0');
    }

    return;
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
        if (error == ERROR_ACCESS_DENIED)
        {
            return;
        }
        else
        {
            _tprintf(_T("Cannot obtain enumeration handle\n"));
            exit(1);
        }   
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
        exit(1);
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
