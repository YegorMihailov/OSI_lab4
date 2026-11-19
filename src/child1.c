#include "common.h"
#include <ctype.h>

int main(void) {
    HANDLE hMap = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, MAP_NAME);

    if (hMap == NULL) {
        print_win_error("Child1: OpenFileMappingA failed");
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
        print_win_error("Child1: MapViewOfFile failed");
        CloseHandle(hMap);
        return EXIT_FAILURE;
    }
    
    HANDLE hEvC1 = OpenEventA(SYNCHRONIZE, FALSE, EV_READY_C1);
    HANDLE hEvC2 = OpenEventA(EVENT_MODIFY_STATE, FALSE, EV_READY_C2);

    if (!hEvC1 || !hEvC2) {
        print_win_error("Child1: OpenEventA failed");
        UnmapViewOfFile(shared);
        CloseHandle(hMap);
        return EXIT_FAILURE;
    }

    while (true) {
        if (WaitForSingleObject(hEvC1, INFINITE) != WAIT_OBJECT_0) {
            print_win_error("Child1: WaitForSingleObject failed");
            break;
        }

        if (shared->is_exit) {
            SetEvent(hEvC2);
            break;
        }

        for (size_t i = 0; shared->buffer[i] != '\0'; ++i) {
            shared->buffer[i] = (char)tolower((unsigned char)shared->buffer[i]);
        }

        if (!SetEvent(hEvC2)) {
            print_win_error("Child1: SetEvent (hEvC2) failed");
            break;
        }
    }

    CloseHandle(hEvC1);
    CloseHandle(hEvC2);
    UnmapViewOfFile(shared);
    CloseHandle(hMap);

    return EXIT_SUCCESS;
}