#ifndef COMMON_H
#define COMMON_H

#include <windows.h>
#include <stdio.h>
#include <stdbool.h>

#define MAP_NAME        "Local\\Lab4_Var14_SharedMemory"
#define EV_READY_C1     "Local\\Lab4_Var14_EventReadyChild1"
#define EV_READY_C2     "Local\\Lab4_Var14_EventReadyChild2"
#define EV_READY_PARENT "Local\\Lab4_Var14_EventReadyParent"

#define BUFFER_SIZE 4096

typedef struct {
    bool is_exit;
    bool is_last_chunk;
    char buffer[BUFFER_SIZE];
} SharedData;

static inline void print_win_error(const char* context) {
    DWORD err = GetLastError();
    fprintf(stderr, "[ERROR] %s (Код ошибки: %lu)\n", context, err);
}

#endif
