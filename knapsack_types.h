#pragma once

#include <chrono>
#include <cstdio>
#include <string>
#include <vector>

using namespace std;
using ll = long long;

struct Item {
    ll value;
    ll weight;
};

struct Instance {
    string name;
    ll W = 0;
    vector<Item> items;
};

struct Run {
    chrono::steady_clock::time_point t0, deadline, lastTick;
    bool progress = false;
    bool timedOut = false;
    ll maxStack = 0;
    ll maxQueue = 0;

    bool tick() {
        auto now = chrono::steady_clock::now();
        if (progress && now - lastTick > chrono::milliseconds(150)) {
            lastTick = now;
            double s = chrono::duration<double>(now - t0).count();
            fprintf(stderr, "\r  running... %.1f s ", s);
        }
        if (now >= deadline) { timedOut = true; return true; }
        return false;
    }
    double elapsedUs() const {
        using namespace chrono;
        return duration<double, micro>(steady_clock::now() - t0).count();
    }
};

enum Status { ST_OK, ST_TIMEOUT, ST_OOM, ST_SKIPPED, ST_ERROR };

struct Result {
    string algo;
    Status status = ST_OK;
    ll value = 0;
    vector<int> items;
    double avgUs = 0;
    int runs = 0;
    ll nodes = 0;
    size_t memBytes = 0;
    string note;
};

size_t memAvailable();
string fmtBytes(size_t bytes);
