#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "knapsack_types.h"

#include <cstdio>
#include <fstream>

string fmtBytes(size_t bytes) {
    char buf[64];
    if (bytes < 1024)                 snprintf(buf, sizeof buf, "%zu B", bytes);
    else if (bytes < 1048576)         snprintf(buf, sizeof buf, "%.1f KB", bytes / 1024.0);
    else if (bytes < 1073741824ULL)   snprintf(buf, sizeof buf, "%.1f MB", bytes / 1048576.0);
    else                              snprintf(buf, sizeof buf, "%.2f GB", bytes / 1073741824.0);
    return buf;
}

size_t memAvailable() {
#ifdef _WIN32
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status)) return (size_t)status.ullAvailPhys;
    return 0;
#else
    ifstream file("/proc/meminfo");
    string line;
    while (getline(file, line)) {
        if (line.rfind("MemAvailable:", 0) == 0) {
            ll availableKb = 0;
            sscanf(line.c_str(), "MemAvailable: %lld", &availableKb);
            return (size_t)availableKb * 1024;
        }
    }
    return 0;
#endif
}
