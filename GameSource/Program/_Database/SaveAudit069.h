#ifndef FLYFF_SAVE_AUDIT_069_H
#define FLYFF_SAVE_AUDIT_069_H

// Best-effort, bounded producer queue. Only the audit thread performs file I/O.
namespace SaveAudit069
{
    enum { CAPACITY = 64, LINE_BYTES = 256, JOB_ID_BYTES = 50 };
#ifndef FLYFF_SAVE_AUDIT_ROTATE_BYTES
#define FLYFF_SAVE_AUDIT_ROTATE_BYTES (16ULL * 1024ULL * 1024ULL)
#endif
    struct State
    {
        CRITICAL_SECTION lock;
        HANDLE wake;
        HANDLE drained;
        BOOL flushRequested;
        volatile LONG flushOk;
        char lines[CAPACITY][LINE_BYTES];
        unsigned head, count;
        BOOL ready;
        volatile LONG dropped;
        volatile LONG rotationFailures;
    };
    static State state = { 0 };
    static INIT_ONCE once = INIT_ONCE_STATIC_INIT;

    static DWORD WINAPI Writer(LPVOID)
    {
        char path[MAX_PATH];
        DWORD length = GetModuleFileNameA(NULL, path, MAX_PATH);
        if (!length || length >= MAX_PATH) return 0;
        while (length && path[length - 1] != '\\' && path[length - 1] != '/') --length;
        if (!length || length + sizeof("SaveAudit.jsonl") >= MAX_PATH) return 0;
        lstrcpyA(path + length, "SaveAudit.jsonl");
        HANDLE file = INVALID_HANDLE_VALUE;
        for (;;)
        {
            WaitForSingleObject(state.wake, INFINITE);
            for (;;)
            {
                char line[LINE_BYTES];
                EnterCriticalSection(&state.lock);
                if (!state.count)
                {
                    const BOOL flush = state.flushRequested;
                    state.flushRequested = FALSE;
                    LeaveCriticalSection(&state.lock);
                    if (flush)
                    {
                        if (file != INVALID_HANDLE_VALUE && !FlushFileBuffers(file))
                        { InterlockedIncrement(&state.dropped); InterlockedExchange(&state.flushOk, 0); }
                        SetEvent(state.drained);
                    }
                    break;
                }
                memcpy(line, state.lines[state.head], LINE_BYTES);
                state.head = (state.head + 1) % CAPACITY;
                --state.count;
                LeaveCriticalSection(&state.lock);
                if (file == INVALID_HANDLE_VALUE)
                    file = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                        NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
                if (file != INVALID_HANDLE_VALUE)
                {
                    LARGE_INTEGER size;
                    const DWORD nextBytes = (DWORD)strlen(line);
                    if (!GetFileSizeEx(file, &size))
                        InterlockedIncrement(&state.rotationFailures);
                    else if (size.QuadPart > 0 && size.QuadPart + nextBytes > FLYFF_SAVE_AUDIT_ROTATE_BYTES)
                    {
                        CloseHandle(file);
                        file = INVALID_HANDLE_VALUE;
                        SYSTEMTIME utc;
                        GetSystemTime(&utc);
                        BOOL moved = FALSE;
                        for (unsigned attempt = 0; attempt < 8; ++attempt)
                        {
                            char archive[MAX_PATH];
                            int n = _snprintf_s(archive, MAX_PATH, _TRUNCATE,
                                "%.*sSaveAudit-%04u%02u%02u-%02u%02u%02u-%lu-%u.jsonl",
                                (int)length, path, utc.wYear, utc.wMonth, utc.wDay,
                                utc.wHour, utc.wMinute, utc.wSecond,
                                (unsigned long)GetTickCount(), attempt);
                            if (n <= 0) break;
                            if (MoveFileExA(path, archive, MOVEFILE_WRITE_THROUGH))
                            { moved = TRUE; break; }
                            DWORD error = GetLastError();
                            if (error != ERROR_ALREADY_EXISTS && error != ERROR_FILE_EXISTS) break;
                        }
                        if (!moved) InterlockedIncrement(&state.rotationFailures);
                        file = CreateFileA(path, FILE_APPEND_DATA, FILE_SHARE_READ | FILE_SHARE_WRITE,
                            NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
                    }
                }
                if (file == INVALID_HANDLE_VALUE) InterlockedIncrement(&state.dropped);
                else
                {
                    DWORD written = 0;
                    DWORD bytes = (DWORD)strlen(line);
                    if (!WriteFile(file, line, bytes, &written, NULL) || written != bytes)
                    { InterlockedIncrement(&state.dropped); CloseHandle(file); file = INVALID_HANDLE_VALUE; }
                }
            }
        }
    }

    static BOOL CALLBACK Initialize(PINIT_ONCE, PVOID, PVOID*)
    {
        InitializeCriticalSection(&state.lock);
        state.wake = CreateEvent(NULL, FALSE, FALSE, NULL);
        state.drained = CreateEvent(NULL, TRUE, FALSE, NULL);
        if (state.wake && state.drained)
        {
            HANDLE worker = CreateThread(NULL, 0, Writer, NULL, 0, NULL);
            if (worker) { CloseHandle(worker); state.ready = TRUE; }
            else { CloseHandle(state.wake); CloseHandle(state.drained); state.wake = state.drained = NULL; }
        }
        else
        {
            if (state.wake) CloseHandle(state.wake);
            if (state.drained) CloseHandle(state.drained);
            state.wake = state.drained = NULL;
        }
        return TRUE;
    }

    // Called after the SQL save worker has drained. Never waits beyond the caller's limit.
    static BOOL Flush(DWORD timeoutMs)
    {
        if (!state.ready) return InterlockedCompareExchange(&state.dropped, 0, 0) == 0
            && InterlockedCompareExchange(&state.rotationFailures, 0, 0) == 0;
        EnterCriticalSection(&state.lock);
        InterlockedExchange(&state.flushOk, 1);
        ResetEvent(state.drained);
        state.flushRequested = TRUE;
        SetEvent(state.wake);
        LeaveCriticalSection(&state.lock);
        return WaitForSingleObject(state.drained, timeoutMs) == WAIT_OBJECT_0
            && InterlockedCompareExchange(&state.flushOk, 0, 0) != 0
            && InterlockedCompareExchange(&state.dropped, 0, 0) == 0
            && InterlockedCompareExchange(&state.rotationFailures, 0, 0) == 0;
    }

    static BOOL JobId(const char* path, char id[JOB_ID_BYTES])
    {
        if (!path) return FALSE;
        const char* name = strrchr(path, '\\');
        name = name ? name + 1 : path;
        const size_t nameLength = strlen(name);
        if (nameLength != 21 && nameLength != 54) return FALSE;
        for (int i = 0; i < 16; ++i)
        {
            const char c = name[i];
            if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return FALSE;
        }
        if (nameLength == 21)
        {
            if (strcmp(name + 16, ".save") != 0) return FALSE;
            memcpy(id, name, 16);
            id[16] = 0;
            return TRUE;
        }
        if (name[16] != '-' || strcmp(name + 49, ".fvs2") != 0) return FALSE;
        for (int i = 17; i < 49; ++i)
        {
            const char c = name[i];
            if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return FALSE;
        }
        memcpy(id, name, 49);
        id[49] = 0;
        return TRUE;
    }

    static void Record(DWORD server, DWORD player, DWORD attempts, const char* eventName, const char* journalPath)
    {
        char id[JOB_ID_BYTES];
        if (!JobId(journalPath, id)) { InterlockedIncrement(&state.dropped); return; }
        InitOnceExecuteOnce(&once, Initialize, NULL, NULL);
        if (!state.ready || !TryEnterCriticalSection(&state.lock)) { InterlockedIncrement(&state.dropped); return; }
        if (state.count < CAPACITY)
        {
            SYSTEMTIME utc;
            GetSystemTime(&utc);
            char* line = state.lines[(state.head + state.count) % CAPACITY];
            int length = _snprintf_s(line, LINE_BYTES, _TRUNCATE,
                "{\"utc\":\"%04u-%02u-%02uT%02u:%02u:%02u.%03uZ\",\"server\":%lu,\"player\":%lu,\"job\":\"%s\",\"attempts\":%lu,\"event\":\"%s\",\"dropped\":%ld}\n",
                utc.wYear, utc.wMonth, utc.wDay, utc.wHour, utc.wMinute, utc.wSecond,
                utc.wMilliseconds, (unsigned long)server, (unsigned long)player, id,
                (unsigned long)attempts, eventName, (long)InterlockedCompareExchange(&state.dropped, 0, 0));
            if (length > 0) { ++state.count; SetEvent(state.wake); }
            else InterlockedIncrement(&state.dropped);
        }
        else InterlockedIncrement(&state.dropped);
        LeaveCriticalSection(&state.lock);
    }
}
#endif
