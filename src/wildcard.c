#include "wildcard.h"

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