#include "common.h"

int main(void) {
    HANDLE hMap = OpenFileMappingA(FILE_MAP_ALL_ACCESS, FALSE, MAP_NAME);
    if (hMap == NULL) {
        print_win_error("Child2: OpenFileMappingA failed");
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
        print_win_error("Child2: MapViewOfFile failed");
        CloseHandle(hMap);
        return EXIT_FAILURE;
    }

    HANDLE hEvC2 = OpenEventA(SYNCHRONIZE, FALSE, EV_READY_C2);
    HANDLE hEvParent = OpenEventA(EVENT_MODIFY_STATE, FALSE, EV_READY_PARENT);

    if (!hEvC2 || !hEvParent) {
        print_win_error("Child2: OpenEventA failed");
        UnmapViewOfFile(shared);
        CloseHandle(hMap);
        return EXIT_FAILURE;
    }

    bool prev_was_space = false;

    while (true) {
        if (WaitForSingleObject(hEvC2, INFINITE) != WAIT_OBJECT_0) {
            print_win_error("Child2: WaitForSingleObject failed");
            break;
        }

        if (shared->is_exit) {
            break;
        }

        size_t read_idx = 0;
        size_t write_idx = 0;

        while (shared->buffer[read_idx] != '\0') {
            char c = shared->buffer[read_idx];
            if (c == ' ') {
                if (!prev_was_space) {
                    shared->buffer[write_idx++] = c;
                    prev_was_space = true;
                }
            } else {
                shared->buffer[write_idx++] = c;
                prev_was_space = false;
            }
            read_idx++;
        }
        shared->buffer[write_idx] = '\0';

        if (shared->is_last_chunk) {
            prev_was_space = false;
        }

        if (!SetEvent(hEvParent)) {
            print_win_error("Child2: SetEvent (hEvParent) failed");
            break;
        }
    }

    CloseHandle(hEvC2);
    CloseHandle(hEvParent);
    UnmapViewOfFile(shared);
    CloseHandle(hMap);

    return EXIT_SUCCESS;
}