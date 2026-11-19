#include "common.h"
#include <string.h>

int main(void) {
    HANDLE hMap = CreateFileMappingA(
        INVALID_HANDLE_VALUE,
        NULL,
        PAGE_READWRITE,
        0,
        sizeof(SharedData),
        MAP_NAME
    );

    if (hMap == NULL) {
        print_win_error("CreateFileMappingA failed");
        return EXIT_FAILURE;
    }

    SharedData* shared = (SharedData*)MapViewOfFile(
        hMap,
        FILE_MAP_ALL_ACCESS,
        0,
        0,
        sizeof(SharedData)
    );

    if (shared == NULL) {
        print_win_error("MapViewOfFile failed");
        CloseHandle(hMap);
        return EXIT_FAILURE;
    }

    ZeroMemory(shared, sizeof(SharedData));

    HANDLE hEvC1 = CreateEventA(NULL, FALSE, FALSE, EV_READY_C1);
    HANDLE hEvC2 = CreateEventA(NULL, FALSE, FALSE, EV_READY_C2);
    HANDLE hEvParent = CreateEventA(NULL, FALSE, FALSE, EV_READY_PARENT);

    if (!hEvC1 || !hEvC2 || !hEvParent) {
        print_win_error("CreateEventA failed");
        UnmapViewOfFile(shared);
        CloseHandle(hMap);
        return EXIT_FAILURE;
    }

    STARTUPINFOA si1 = { sizeof(si1) }, si2 = { sizeof(si2) };
    PROCESS_INFORMATION pi1 = { 0 }, pi2 = { 0 };

    char cmd1[] = "child1.exe";
    char cmd2[] = "child2.exe";

    if (!CreateProcessA(NULL, cmd1, NULL, NULL, FALSE, 0, NULL, NULL, &si1, &pi1)) {
        print_win_error("CreateProcessA (child1) failed");
        return EXIT_FAILURE;
    }

    if (!CreateProcessA(NULL, cmd2, NULL, NULL, FALSE, 0, NULL, NULL, &si2, &pi2)) {
        print_win_error("CreateProcessA (child2) failed");
        TerminateProcess(pi1.hProcess, 1);
        CloseHandle(pi1.hProcess);
        CloseHandle(pi1.hThread);
        return EXIT_FAILURE;
    }

    printf("Input:");

    char temp_buf[BUFFER_SIZE];
    bool at_line_start = true;

    while (fgets(temp_buf, BUFFER_SIZE, stdin) != NULL) 
    {
        if (at_line_start && (temp_buf[0] == "\n" || temp_buf[0] == "\r")) {
            break;
        }

        size_t len = strlen(temp_buf);
        bool has_newline = (len > 0 && temp_buf[len - 1] == '\n');

        memcpy(shared->buffer, temp_buf, len + 1);
        shared->is_last_chunk = has_newline;
        shared->is_exit = false;

        if (!SetEvent(hEvC1)) {
            print_win_error("SetEvent (hEvC1) failed");
            break;
        }

        if (WaitForSingleObject(hEvParent, INFINITE) != WAIT_OBJECT_0) {
            print_win_error("WaitForSingleObject (hEvParent) failed");
            break;
        }

        fputs(shared->buffer, stdout);
        fflush(stdout);

        at_line_start = has_newline;
    }
    

    shared->is_exit = true;

    SetEvent(hEvC1);

    HANDLE children[2] = { pi1.hProcess, pi2.hProcess };
    WaitForMultipleObjects(2, children, TRUE, INFINITE);

    CloseHandle(pi1.hProcess);
    CloseHandle(pi1.hThread);
    CloseHandle(pi2.hProcess);
    CloseHandle(pi2.hThread);

    CloseHandle(hEvC1);
    CloseHandle(hEvC2);
    CloseHandle(hEvParent);

    UnmapViewOfFile(shared);
    CloseHandle(hMap);

    return EXIT_SUCCESS;
}