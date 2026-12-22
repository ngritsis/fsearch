#include "token.h"
#include <stdio.h>
#include <tchar.h>

static void open_process_token(HANDLE* token)
{   
    if (!OpenProcessToken(GetCurrentProcess(), 
                        TOKEN_QUERY, token))
    {
        _tprintf(_T("Cannot gain access to the process token\n"));
        exit(1);
    }   

    return;
}

static void check_token_elevation(HANDLE* token)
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
