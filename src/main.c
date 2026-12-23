// Program should run in Windows command prompt or powershell with admin rights 
// Input filename for search and starting directory path in that order
// Each input should be wrapped in "" in the command line
// Will NOT work if requested folder is IN any archive files (.zip, .rar etc)
// Otherwise it's a case insensitive search that supports Unicode characters and wildcards

#include <stdio.h>

#include "queue.h"
#include "token.h"
#include "wildcard.h"
#include "search.h"

// Handles Unicode characters not being printed correctly in the terminal
#include <fcntl.h>
#include <io.h>  

// Handles user input and program flow
void handle_program_flow(PATH_QUEUE* queue, int argc, TCHAR* argv[]);

// Checks if an argument given by the user is a valid path
int is_path(const TCHAR* argument);

// Retrieves the current working directory
void get_current_dir(TCHAR* buffer);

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

        // Normalize trailing backslash: remove it unless dir is a drive root (e.g. "C:\")
        size_t len = _tcslen(dir);
        if (len > 1 && dir[len - 1] == _T('\\'))
        {
            // Keep the backslash if dir is a root like "C:\"
            if (!(len == 3 && dir[1] == _T(':')))
            {
                dir[len - 1] = _T('\0');
            }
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

void get_current_dir(TCHAR* buffer)
{
    // Length of bytes without the null terminator written in the buffer 
    DWORD length = GetCurrentDirectory(MAX_PATH, buffer);

    // Check if the current directory has been retrieved
    if (length == 0 || length > MAX_PATH)
    {
        _tprintf(_T("Failed to retrieve current working directory\n"));
        exit(1);
    }

    return;
}