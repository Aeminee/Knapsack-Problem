

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <iomanip>
#include <limits>
#include <queue>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>
#include <filesystem>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

using namespace std;
typedef long long ll;
namespace fs = std::filesystem;

static bool g_color = false;

static string painted(const char* code, const string& s) {
    if (!g_color) return s;
    return string(code) + s + "\x1b[0m";
}
static string green(const string& s)  { return painted("\x1b[32m", s); }
static string red(const string& s)    { return painted("\x1b[31m", s); }
static string yellow(const string& s) { return painted("\x1b[33m", s); }
static string blue(const string& s)   { return painted("\x1b[1;34m", s); }
static string dimTxt(const string& s)   { return painted("\x1b[2m", s); }
static string boldTxt(const string& s)  { return painted("\x1b[1m", s); }

static string pad(const string& s, size_t w) {
    return s.size() < w ? s + string(w - s.size(), ' ') : s;
}
static string padL(const string& s, size_t w) {
    return s.size() < w ? string(w - s.size(), ' ') + s : s;
}

static string fmtTime(double us) {
    char buf[64];
    if (us < 1)              snprintf(buf, sizeof buf, "%.0f ns", us * 1000);
    else if (us < 1000)      snprintf(buf, sizeof buf, "%.1f us", us);
    else if (us < 1000000)   snprintf(buf, sizeof buf, "%.2f ms", us / 1000.0);
    else                     snprintf(buf, sizeof buf, "%.2f s", us / 1000000.0);
    return buf;
}
static string fmtBytes(size_t b) {
    char buf[64];
    if (b < 1024)                 snprintf(buf, sizeof buf, "%zu B", b);
    else if (b < 1048576)         snprintf(buf, sizeof buf, "%.1f KB", b / 1024.0);
    else if (b < 1073741824ULL)   snprintf(buf, sizeof buf, "%.1f MB", b / 1048576.0);
    else                          snprintf(buf, sizeof buf, "%.2f GB", b / 1073741824.0);
    return buf;
}
static string fmtNum(ll v) {
    char buf[32]; snprintf(buf, sizeof buf, "%lld", v); return buf;
}

static size_t memAvailable() {
#ifdef _WIN32
    MEMORYSTATUSEX status;
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status)) return (size_t)status.ullAvailPhys;
    return 0;
#else
    ifstream f("/proc/meminfo");
    string line;
    while (getline(f, line)) {
        if (line.rfind("MemAvailable:", 0) == 0) {
            ll kb = 0;
            sscanf(line.c_str(), "MemAvailable: %lld", &kb);
            return (size_t)kb * 1024;
        }
    }
    return 0;
#endif
}

struct Item { ll value, weight; };

struct Instance {
    string name;
    ll W = 0;
    vector<Item> items;
};

static ll itemsWeight(const Instance& a, const vector<int>& sel) {
    ll w = 0; for (int i : sel) w += a.items[i].weight; return w;
}

static string stripComment(const string& line) {
    size_t c = line.find_first_of("#;%");
    size_t s = line.find("//");
    size_t cut = string::npos;
    if (c != string::npos) cut = c;
    if (s != string::npos && (cut == string::npos || s < cut)) cut = s;
    return cut == string::npos ? line : line.substr(0, cut);
}

static vector<ll> numsIn(const string& line) {
    vector<ll> v;
    size_t i = 0;
    while (i < line.size()) {
        if (isdigit((unsigned char)line[i]) || (line[i] == '-' && i + 1 < line.size() && isdigit((unsigned char)line[i + 1]))) {
            size_t j = i + (line[i] == '-' ? 1 : 0);
            while (j < line.size() && isdigit((unsigned char)line[j])) j++;
            v.push_back(stoll(line.substr(i, j - i)));
            i = j;
        } else i++;
    }
    return v;
}

static bool parseInstance(const string& path, bool swapOrder, Instance& inst, string& err) {
    ifstream in(path);
    if (!in) { err = "cannot open " + path; return false; }

    vector<vector<ll>> lines;
    string raw;
    while (getline(in, raw)) {
        vector<ll> v = numsIn(stripComment(raw));
        if (!v.empty()) lines.push_back(v);
    }
    if (lines.empty()) { err = "no numbers in " + path; return false; }

    ll W = -1;
    size_t n = 0, first = 0;
    bool haveHeader = false;

    if (lines[0].size() == 2 && lines[0][0] >= 0 && lines[0][1] >= 0) {
        ll nTry = lines[0][0];
        size_t tok = 0;
        for (size_t k = 1; k < lines.size(); k++) tok += lines[k].size();
        bool pairsLike = tok == (size_t)(2 * nTry);
        bool idsLike   = lines.size() - 1 == (size_t)nTry && nTry > 0 && lines[1].size() == 3;
        bool blockLike = lines.size() == 3 && lines[1].size() == (size_t)nTry
                                              && lines[2].size() == (size_t)nTry;
        if (pairsLike || idsLike || blockLike) {
            n = (size_t)nTry; W = lines[0][1]; first = 1; haveHeader = true;
        }
    }

    if (!haveHeader && lines.size() >= 2 && lines[0].size() == 1 && lines[1].size() == 1) {
        ll nTry = lines[0][0];
        size_t tok = 0;
        for (size_t k = 2; k < lines.size(); k++) tok += lines[k].size();
        if (tok == (size_t)(2 * nTry)) {
            n = (size_t)nTry; W = lines[1][0]; first = 2; haveHeader = true;
        }
    }

    if (!haveHeader && lines[0].size() == 1) {
        size_t restLines = lines.size() - 1;
        if (restLines > 0 && lines[0][0] >= 0 && (size_t)lines[0][0] != restLines) {
            W = lines[0][0]; n = restLines; first = 1; haveHeader = true;
        }
    }
    if (!haveHeader) {
        err = "could not find the n/W header (see README for accepted formats)";
        return false;
    }
    if (W < 0) { err = "negative capacity"; return false; }

    vector<Item> items;
    if (first == lines.size()) {

    } else if (lines[first].size() == 3 && lines.size() - first == n) {

        for (size_t k = 0; k < n; k++) {
            const vector<ll>& r = lines[first + k];
            if (r.size() != 3) { err = "line " + to_string(first + k + 1) + " does not have 3 numbers"; return false; }
            items.push_back({ swapOrder ? r[2] : r[1], swapOrder ? r[1] : r[2] });
        }
    } else if (lines.size() - first == 2 && lines[first].size() == n && lines[first + 1].size() == n) {

        const vector<ll>& a = lines[first];
        const vector<ll>& b = lines[first + 1];
        for (size_t k = 0; k < n; k++)
            items.push_back({ swapOrder ? b[k] : a[k], swapOrder ? a[k] : b[k] });
    } else if (lines.size() - first == 1 && lines[first].size() == 2 * n) {

        const vector<ll>& r = lines[first];
        for (size_t k = 0; k < n; k++)
            items.push_back({ swapOrder ? r[n + k] : r[k], swapOrder ? r[k] : r[n + k] });
    } else {

        if (lines.size() - first != n) {
            err = "expected " + to_string(n) + " item lines, found " + to_string(lines.size() - first);
            return false;
        }
        for (size_t k = 0; k < n; k++) {
            const vector<ll>& r = lines[first + k];
            if (r.size() != 2) { err = "line " + to_string(first + k + 1) + " does not have 2 numbers"; return false; }
            items.push_back({ swapOrder ? r[1] : r[0], swapOrder ? r[0] : r[1] });
        }
    }

    for (size_t k = 0; k < items.size(); k++) {
        if (items[k].weight < 0) { err = "negative weight on item " + to_string(k); return false; }
        if (items[k].value < 0) {
            fprintf(stderr, "warning: item %zu has a negative value, results not guaranteed\n", k);
        }
    }

    if (!items.empty()) {
        int overW = 0, overSwap = 0;
        for (auto& it : items) {
            if (it.weight > W) overW++;
            if (it.value  > W) overSwap++;
        }
        if (overW > 0 && overSwap == 0) {
            fprintf(stderr, "note: %d/%zu items are heavier than W when read as \"value weight\",\n", overW, items.size());
            fprintf(stderr, "      but none is when read as \"weight value\" -> try --swap if results look wrong\n");
        }
    }

    inst.name = fs::path(path).filename().string();
    inst.W = W;
    inst.items = items;
    return true;
}

static string trim(const string& s) {
    size_t first = s.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    size_t last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

static bool parseCsvRow(const string& line, vector<string>& fields) {
    fields.clear();
    string field;
    bool quoted = false;
    for (size_t i = 0; i < line.size(); i++) {
        char ch = line[i];
        if (quoted) {
            if (ch == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    field += '"';
                    i++;
                } else {
                    quoted = false;
                }
            } else {
                field += ch;
            }
        } else if (ch == ',') {
            fields.push_back(trim(field));
            field.clear();
        } else if (ch == '"' && field.empty()) {
            quoted = true;
        } else {
            field += ch;
        }
    }
    if (quoted) return false;
    fields.push_back(trim(field));
    return true;
}

static bool parseCsvInteger(const string& field, ll& value) {
    string s = trim(field);
    if (s.empty()) return false;
    try {
        size_t used = 0;
        value = stoll(s, &used);
        return used == s.size();
    } catch (const exception&) {
        return false;
    }
}

static bool readCsvHeader(const string& path, vector<string>& header) {
    ifstream in(path);
    string line;
    if (!in || !getline(in, line) || !parseCsvRow(line, header)) return false;
    for (string& column : header) {
        transform(column.begin(), column.end(), column.begin(),
                  [](unsigned char ch) { return (char)tolower(ch); });
    }
    return true;
}

static size_t csvColumn(const vector<string>& header, const string& name) {
    for (size_t i = 0; i < header.size(); i++)
        if (header[i] == name) return i;
    return string::npos;
}

static bool parseDatasetPair(const string& firstPath, const string& secondPath,
                             bool swapOrder, vector<Instance>& instances,
                             bool& detected, string& err) {
    detected = false;
    vector<string> firstHeader, secondHeader;
    if (!readCsvHeader(firstPath, firstHeader) || !readCsvHeader(secondPath, secondHeader))
        return true;

    auto isInstancesHeader = [](const vector<string>& h) {
        return csvColumn(h, "instance_id") != string::npos &&
               csvColumn(h, "n") != string::npos &&
               csvColumn(h, "capacity") != string::npos;
    };
    auto isItemsHeader = [](const vector<string>& h) {
        return csvColumn(h, "instance_id") != string::npos &&
               csvColumn(h, "item_index") != string::npos &&
               csvColumn(h, "weight") != string::npos &&
               csvColumn(h, "profit") != string::npos;
    };

    bool firstIsInstances = isInstancesHeader(firstHeader);
    bool secondIsInstances = isInstancesHeader(secondHeader);
    bool firstIsItems = isItemsHeader(firstHeader);
    bool secondIsItems = isItemsHeader(secondHeader);
    detected = firstIsInstances || secondIsInstances || firstIsItems || secondIsItems;
    if (!detected) return true;

    string instancesPath, itemsPath;
    vector<string> instancesHeader, itemsHeader;
    if (firstIsInstances && secondIsItems) {
        instancesPath = firstPath; itemsPath = secondPath;
        instancesHeader = firstHeader; itemsHeader = secondHeader;
    } else if (secondIsInstances && firstIsItems) {
        instancesPath = secondPath; itemsPath = firstPath;
        instancesHeader = secondHeader; itemsHeader = firstHeader;
    } else {
        err = "expected one instances CSV (instance_id, n, capacity) and one items CSV (instance_id, item_index, weight, profit)";
        return false;
    }

    const size_t instanceIdCol = csvColumn(instancesHeader, "instance_id");
    const size_t nCol = csvColumn(instancesHeader, "n");
    const size_t capacityCol = csvColumn(instancesHeader, "capacity");
    const size_t itemIdCol = csvColumn(itemsHeader, "instance_id");
    const size_t itemIndexCol = csvColumn(itemsHeader, "item_index");
    const size_t weightCol = csvColumn(itemsHeader, "weight");
    const size_t profitCol = csvColumn(itemsHeader, "profit");

    struct DatasetInstance {
        Instance instance;
        vector<bool> seen;
    };
    vector<DatasetInstance> loaded;
    unordered_map<string, size_t> byId;
    ifstream instanceFile(instancesPath);
    string line;
    getline(instanceFile, line);
    size_t lineNumber = 1;
    while (getline(instanceFile, line)) {
        lineNumber++;
        vector<string> fields;
        if (!parseCsvRow(line, fields) ||
            fields.size() <= max(instanceIdCol, max(nCol, capacityCol))) {
            err = instancesPath + ":" + to_string(lineNumber) + ": malformed CSV row";
            return false;
        }
        string id = fields[instanceIdCol];
        ll nValue, capacity;
        if (id.empty() || !parseCsvInteger(fields[nCol], nValue) ||
            !parseCsvInteger(fields[capacityCol], capacity) ||
            nValue < 0 || nValue > numeric_limits<int>::max() || capacity < 0) {
            err = instancesPath + ":" + to_string(lineNumber) + ": invalid instance id, item count, or capacity";
            return false;
        }
        if (byId.find(id) != byId.end()) {
            err = instancesPath + ":" + to_string(lineNumber) + ": duplicate instance_id " + id;
            return false;
        }
        DatasetInstance entry;
        entry.instance.name = id;
        entry.instance.W = capacity;
        entry.instance.items.resize((size_t)nValue);
        entry.seen.resize((size_t)nValue, false);
        byId[id] = loaded.size();
        loaded.push_back(std::move(entry));
    }
    if (loaded.empty()) {
        err = "no instances found in " + instancesPath;
        return false;
    }

    ifstream itemsFile(itemsPath);
    getline(itemsFile, line);
    lineNumber = 1;
    while (getline(itemsFile, line)) {
        lineNumber++;
        vector<string> fields;
        if (!parseCsvRow(line, fields) ||
            fields.size() <= max(itemIdCol, max(itemIndexCol, max(weightCol, profitCol)))) {
            err = itemsPath + ":" + to_string(lineNumber) + ": malformed CSV row";
            return false;
        }
        auto found = byId.find(fields[itemIdCol]);
        if (found == byId.end()) {
            err = itemsPath + ":" + to_string(lineNumber) + ": unknown instance_id " + fields[itemIdCol];
            return false;
        }
        DatasetInstance& entry = loaded[found->second];
        ll itemIndex, weight, profit;
        if (!parseCsvInteger(fields[itemIndexCol], itemIndex) ||
            !parseCsvInteger(fields[weightCol], weight) ||
            !parseCsvInteger(fields[profitCol], profit) ||
            itemIndex < 1 || itemIndex > (ll)entry.instance.items.size() || weight < 0) {
            err = itemsPath + ":" + to_string(lineNumber) + ": invalid item index, weight, or profit";
            return false;
        }
        size_t index = (size_t)itemIndex - 1;
        if (entry.seen[index]) {
            err = itemsPath + ":" + to_string(lineNumber) + ": duplicate item_index for " + fields[itemIdCol];
            return false;
        }
        entry.seen[index] = true;
        entry.instance.items[index] = swapOrder ? Item{weight, profit} : Item{profit, weight};
        if (profit < 0)
            fprintf(stderr, "warning: instance %s item %lld has a negative profit, results not guaranteed\n",
                    fields[itemIdCol].c_str(), itemIndex);
    }

    for (DatasetInstance& entry : loaded) {
        if (find(entry.seen.begin(), entry.seen.end(), false) != entry.seen.end()) {
            err = "items CSV is missing one or more items for instance " + entry.instance.name;
            return false;
        }
        instances.push_back(std::move(entry.instance));
    }
    return true;
}

static bool appendCsvDataset(const fs::path& csvPath, const fs::path& root,
                             bool swapOrder, vector<Instance>& instances,
                             string& err) {
    string filename = csvPath.filename().string();
    string pairedName;
    if (filename.rfind("instances_", 0) == 0)
        pairedName = "items_" + filename.substr(10);
    else if (filename.rfind("items_", 0) == 0)
        pairedName = "instances_" + filename.substr(6);
    else if (filename == "instances.csv")
        pairedName = "items.csv";
    else if (filename == "items.csv")
        pairedName = "instances.csv";
    else {
        err = "unrecognized dataset CSV name: " + csvPath.string();
        return false;
    }

    fs::path pairedPath = csvPath.parent_path() / pairedName;
    fs::path instancePath = filename.rfind("items", 0) == 0 || filename == "items.csv"
        ? pairedPath : csvPath;
    fs::path itemPath = instancePath == csvPath ? pairedPath : csvPath;
    vector<Instance> loaded;
    bool detected = false;
    if (!parseDatasetPair(instancePath.string(), itemPath.string(), swapOrder,
                          loaded, detected, err))
        return false;
    if (!detected) {
        err = "could not recognize paired dataset CSV headers near " + csvPath.string();
        return false;
    }

    string folder = csvPath.parent_path().filename().string();
    if (!root.empty() && !folder.empty())
        for (Instance& inst : loaded) inst.name = folder + "/" + inst.name;
    instances.insert(instances.end(),
                     make_move_iterator(loaded.begin()),
                     make_move_iterator(loaded.end()));
    return true;
}

static bool appendInputPath(const fs::path& inputPath, bool swapOrder,
                            vector<Instance>& instances, string& err) {
    if (!fs::is_directory(inputPath)) {
        if (inputPath.extension() == ".csv")
            return appendCsvDataset(inputPath, fs::path(), swapOrder, instances, err);
        Instance inst;
        if (!parseInstance(inputPath.string(), swapOrder, inst, err)) return false;
        instances.push_back(std::move(inst));
        return true;
    }

    vector<fs::path> files;
    for (const auto& entry : fs::recursive_directory_iterator(inputPath)) {
        if (!entry.is_regular_file()) continue;
        string filename = entry.path().filename().string();
        if (entry.path().extension() == ".txt" ||
            (entry.path().extension() == ".csv" &&
             (filename.rfind("instances_", 0) == 0 || filename == "instances.csv")))
            files.push_back(entry.path());
    }
    sort(files.begin(), files.end());
    if (files.empty()) {
        err = "no supported instance files found in " + inputPath.string();
        return false;
    }

    for (const fs::path& file : files) {
        if (file.extension() == ".csv") {
            if (!appendCsvDataset(file, inputPath, swapOrder, instances, err)) return false;
        } else {
            Instance inst;
            if (!parseInstance(file.string(), swapOrder, inst, err)) return false;
            fs::path relative = fs::relative(file.parent_path(), inputPath);
            if (relative != ".") inst.name = relative.string() + "/" + inst.name;
            instances.push_back(std::move(inst));
        }
    }
    return true;
}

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
        return chrono::duration<double, micro>(chrono::steady_clock::now() - t0).count();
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

static string statusStr(Status s) {
    switch (s) {
        case ST_OK:      return "OK";
        case ST_TIMEOUT: return "TIMEOUT";
        case ST_OOM:     return "OUT OF MEMORY";
        case ST_SKIPPED: return "SKIPPED";
        default:         return "ERROR";
    }
}
static string paintStatus(Status s) {
    switch (s) {
        case ST_OK:      return green("OK");
        case ST_TIMEOUT: return yellow("TIMEOUT");
        case ST_OOM:     return red("OUT OF MEMORY");
        case ST_SKIPPED: return dimTxt("SKIPPED");
        default:         return red("ERROR");
    }
}

static void dfsRec(const vector<Item>& it, int i, ll cap, ll cur,
                   vector<int>& curItems, ll& best, vector<int>& bestItems,
                   Run& run, ll& nodes) {
    if (run.timedOut) return;
    if ((++nodes & 0xFFFF) == 0 && run.tick()) return;
    if (i == (int)it.size()) {
        if (cur > best) { best = cur; bestItems = curItems; }
        return;
    }
    dfsRec(it, i + 1, cap, cur, curItems, best, bestItems, run, nodes);
    if (it[i].weight <= cap) {
        curItems.push_back(i);
        dfsRec(it, i + 1, cap - it[i].weight, cur + it[i].value, curItems, best, bestItems, run, nodes);
        curItems.pop_back();
    }
}

static Result knapsackDfsRec(const Instance& inst, Run& run) {
    Result r; r.algo = "dfs-rec";
    ll best = -1, nodes = 0;
    vector<int> curItems, bestItems;
    dfsRec(inst.items, 0, inst.W, 0, curItems, best, bestItems, run, nodes);
    r.nodes = nodes;
    if (run.timedOut) { r.status = ST_TIMEOUT; return r; }
    r.value = best;
    r.items = bestItems;
    r.memBytes = (inst.items.size() + 2) * 96;
    return r;
}

struct DfsFrame {
    int i;
    ll cap, val;
    vector<int> taken;
};

static Result knapsackDfsIter(const Instance& inst, Run& run) {
    Result r; r.algo = "dfs-iter";
    vector<DfsFrame> st;
    st.push_back({0, inst.W, 0, vector<int>()});
    ll best = -1, nodes = 0;
    vector<int> bestItems;
    size_t maxStack = 1;

    while (!st.empty()) {
        DfsFrame f = st.back();
        st.pop_back();
        if ((++nodes & 0xFFFF) == 0 && run.tick()) {
            r.status = ST_TIMEOUT;
            r.nodes = nodes;
            return r;
        }
        if (f.i == (int)inst.items.size()) {
            if (f.val > best) { best = f.val; bestItems = f.taken; }
            continue;
        }
        const Item& it = inst.items[f.i];
        st.push_back({f.i + 1, f.cap, f.val, f.taken});
        if (it.weight <= f.cap) {
            st.push_back({f.i + 1, f.cap - it.weight, f.val + it.value, f.taken});
            st.back().taken.push_back((int)f.i);
        }
        if (st.size() > maxStack) maxStack = st.size();
    }
    r.value = best;
    r.items = bestItems;
    r.nodes = nodes;
    run.maxStack = (ll)maxStack;
    r.memBytes = maxStack * (sizeof(DfsFrame) + 8 * inst.items.size());
    return r;
}

struct BfsState {
    int i;
    ll cap, val;
    vector<int> taken;
};

static Result knapsackBfs(const Instance& inst, Run& run) {
    Result r; r.algo = "bfs";
    queue<BfsState> q;
    q.push({0, inst.W, 0, vector<int>()});
    ll best = -1, nodes = 0;
    vector<int> bestItems;
    size_t maxQueue = 1;

    size_t stateBytes = sizeof(BfsState) + 8 * inst.items.size();
    size_t avail = memAvailable();
    size_t qLimit = avail ? avail / stateBytes / 2 : (size_t)20000000;

    while (!q.empty()) {
        BfsState s = q.front();
        q.pop();
        if ((++nodes & 0xFFFF) == 0 && run.tick()) {
            r.status = ST_TIMEOUT;
            r.nodes = nodes;
            return r;
        }
        if (s.i == (int)inst.items.size()) {
            if (s.val > best) { best = s.val; bestItems = s.taken; }
            continue;
        }
        const Item& it = inst.items[s.i];
        q.push({s.i + 1, s.cap, s.val, s.taken});
        if (it.weight <= s.cap) {
            q.push({s.i + 1, s.cap - it.weight, s.val + it.value, s.taken});
            q.back().taken.push_back((int)s.i);
        }
        if (q.size() > maxQueue) maxQueue = q.size();
        if (q.size() > qLimit) {
            r.status = ST_OOM;
            r.note = "queue would need about " + fmtBytes(q.size() * stateBytes);
            return r;
        }
    }
    r.value = best;
    r.items = bestItems;
    r.nodes = nodes;
    run.maxQueue = (ll)maxQueue;
    r.memBytes = maxQueue * stateBytes;
    return r;
}

static bool allocDpTable(size_t cells, ll init, vector<ll>& memo, string& why) {
    if (cells == 0 || cells > SIZE_MAX / sizeof(ll)) { why = "n*W is too large"; return false; }
    size_t need = cells * sizeof(ll);
    size_t avail = memAvailable();
    if (avail && need > avail / 4 * 3) { why = "table would need " + fmtBytes(need); return false; }
    try { memo.assign(cells, init); }
    catch (bad_alloc&) { why = "table would need " + fmtBytes(need); return false; }
    return true;
}

static bool dpTableSize(size_t n, ll W, size_t& cells) {
    if (W < 0 || W == numeric_limits<ll>::max() ||
        (unsigned long long)W >= (unsigned long long)SIZE_MAX ||
        n == SIZE_MAX)
        return false;
    size_t rows = n + 1;
    size_t columns = (size_t)W + 1;
    if (rows == 0 || columns == 0 || rows > SIZE_MAX / columns) return false;
    cells = rows * columns;
    return true;
}

static ll dpTop(const vector<Item>& it, vector<ll>& memo, int i, ll c, ll W,
                Run& run, ll& nodes) {
    ll& cell = memo[(size_t)i * (W + 1) + c];
    if (cell >= 0) return cell;
    if (run.timedOut) return 0;
    if ((++nodes & 0xFFFF) == 0 && run.tick()) return 0;
    ll res;
    if (i == (int)it.size()) res = 0;
    else {
        res = dpTop(it, memo, i + 1, c, W, run, nodes);
        if (it[i].weight <= c) {
            ll take = it[i].value + dpTop(it, memo, i + 1, c - it[i].weight, W, run, nodes);
            if (take > res) res = take;
        }
    }
    cell = res;
    return res;
}

static Result dpTopDown(const Instance& inst, Run& run) {
    Result r; r.algo = "dp-top";
    ll n = (ll)inst.items.size();
    ll W = inst.W;
    vector<ll> memo;
    string why;
    size_t cells = 0;
    if (!dpTableSize((size_t)n, W, cells)) {
        r.status = ST_OOM; r.note = "n*W is too large"; return r;
    }
    if (!allocDpTable(cells, -1, memo, why)) {
        r.status = ST_OOM; r.note = why; return r;
    }
    ll nodes = 0;
    ll best = dpTop(inst.items, memo, 0, W, W, run, nodes);
    if (run.timedOut) { r.status = ST_TIMEOUT; r.nodes = nodes; return r; }

    vector<int> sel;
    ll c = W;
    for (int i = 0; i < (int)n; i++) {
        const Item& it = inst.items[i];
        if (it.weight > c) continue;
        ll skip = memo[(size_t)(i + 1) * (W + 1) + c];
        ll take = it.value + memo[(size_t)(i + 1) * (W + 1) + (c - it.weight)];
        if (take > skip) { sel.push_back(i); c -= it.weight; }
    }
    r.value = best;
    r.items = sel;
    r.nodes = nodes;
    r.memBytes = memo.size() * sizeof(ll);
    return r;
}

static Result dpBottomUp(const Instance& inst, Run& run) {
    Result r; r.algo = "dp-bottom";
    size_t n = inst.items.size();
    size_t cells = 0;
    if (!dpTableSize(n, inst.W, cells)) {
        r.status = ST_OOM; r.note = "n*W is too large"; return r;
    }
    size_t rowLen = (size_t)inst.W + 1;
    vector<ll> dp;
    string why;
    if (!allocDpTable(cells, 0, dp, why)) {
        r.status = ST_OOM; r.note = why; return r;
    }

    ll nodes = 0;
    bool aborted = false;
    for (size_t i = 1; i <= n && !aborted; i++) {
        const Item& it = inst.items[i - 1];
        ll* cur  = &dp[i * rowLen];
        ll* prev = &dp[(i - 1) * rowLen];
        for (ll c = 0; c <= inst.W; c++) {
            if ((++nodes & 0xFFFF) == 0 && run.tick()) { aborted = true; break; }
            ll best = prev[c];
            if (it.weight <= c) {
                ll take = it.value + prev[c - it.weight];
                if (take > best) best = take;
            }
            cur[c] = best;
        }
    }
    if (aborted || run.timedOut) { r.status = ST_TIMEOUT; r.nodes = nodes; return r; }

    vector<int> sel;
    ll c = inst.W;
    for (size_t i = n; i >= 1; i--) {
        if (dp[i * rowLen + c] != dp[(i - 1) * rowLen + c]) {
            sel.push_back((int)(i - 1));
            c -= inst.items[i - 1].weight;
        }
    }
    reverse(sel.begin(), sel.end());

    r.value = dp[n * rowLen + inst.W];
    r.items = sel;
    r.nodes = nodes;
    r.memBytes = dp.size() * sizeof(ll);
    return r;
}

struct Config {
    double timeoutSec = 0.1;
    int repeats = 1;
    int maxExhaustiveN = 20;
    bool progress = false;
    bool swapOrder = false;
    string csvPath = "results.csv";
};

static const char* ALGO_IDS[]    = { "dfs-rec", "dfs-iter", "bfs", "dp-top", "dp-bottom" };
static const char* ALGO_LONG[]   = { "recursive DFS (include/exclude each item)",
                                     "iterative DFS (explicit stack)",
                                     "BFS (queue, level by level)",
                                     "top-down DP (recursion + memoization)",
                                     "bottom-up DP (tabulation)" };

static bool verifyItems(const Instance& inst, const Result& r, string& why) {
    ll w = 0, v = 0;
    for (int i : r.items) {
        if (i < 0 || i >= (int)inst.items.size()) { why = "invalid index in item list"; return false; }
        w += inst.items[i].weight;
        v += inst.items[i].value;
    }
    if (w > inst.W) { why = "items weigh " + to_string(w) + " > W=" + to_string(inst.W); return false; }
    if (v != r.value) { why = "items sum to " + to_string(v) + " but value is " + to_string(r.value); return false; }
    return true;
}

struct FractionalSelection {
    int index;
    long double fraction;
};

struct FractionalResult {
    string algo;
    Status status = ST_OK;
    long double value = 0;
    vector<FractionalSelection> selections;
    double avgUs = 0;
    int runs = 0;
    ll nodes = 0;
    size_t memBytes = 0;
    string note;
};

enum FractionalStrategy {
    FRACTIONAL_HIGHEST_VALUE = 0,
    FRACTIONAL_LOWEST_WEIGHT = 1,
    FRACTIONAL_BEST_RATIO = 2
};

static FractionalResult fractionalGreedy(const Instance& inst, FractionalStrategy strategy, Run& run) {
    FractionalResult r;
    if (strategy == FRACTIONAL_HIGHEST_VALUE) r.algo = "fractional-value";
    else if (strategy == FRACTIONAL_LOWEST_WEIGHT) r.algo = "fractional-weight";
    else r.algo = "fractional-ratio";

    vector<int> order(inst.items.size());
    for (size_t i = 0; i < order.size(); i++) order[i] = (int)i;

    sort(order.begin(), order.end(), [&](int a, int b) {
        const Item& x = inst.items[a];
        const Item& y = inst.items[b];
        if (strategy == FRACTIONAL_HIGHEST_VALUE) {
            if (x.value != y.value) return x.value > y.value;
            if (x.weight != y.weight) return x.weight < y.weight;
        } else if (strategy == FRACTIONAL_LOWEST_WEIGHT) {
            if (x.weight != y.weight) return x.weight < y.weight;
            if (x.value != y.value) return x.value > y.value;
        } else {
            if (x.weight == 0 && y.weight != 0) return true;
            if (x.weight != 0 && y.weight == 0) return false;
            if (x.weight == 0 && y.weight == 0) {
                if (x.value != y.value) return x.value > y.value;
            } else {
                long double rx = (long double)x.value / (long double)x.weight;
                long double ry = (long double)y.value / (long double)y.weight;
                if (rx != ry) return rx > ry;
            }
        }
        return a < b;
    });

    long double remaining = (long double)inst.W;
    long double total = 0;
    r.nodes = (ll)inst.items.size();
    r.memBytes = order.size() * sizeof(int);

    for (int index : order) {
        if (chrono::steady_clock::now() >= run.deadline) {
            r.status = ST_TIMEOUT;
            r.note = "timeout";
            r.value = 0;
            r.selections.clear();
            return r;
        }
        if (remaining <= 0) break;
        const Item& item = inst.items[index];
        if (item.weight == 0) {
            r.selections.push_back({index, 1.0L});
            total += item.value;
            continue;
        }
        long double fraction = remaining >= item.weight ? 1.0L : remaining / (long double)item.weight;
        r.selections.push_back({index, fraction});
        total += (long double)item.value * fraction;
        remaining -= (long double)item.weight * fraction;
        if (remaining < 0) remaining = 0;
    }
    r.value = total;
    return r;
}

static FractionalResult runFractionalOne(const Instance& inst, FractionalStrategy strategy,
                                         const Config& cfg) {
    vector<double> times;
    FractionalResult res;
    int attempts = 0;
    for (int rep = 0; rep < cfg.repeats; rep++) {
        attempts++;
        Run run;
        run.progress = cfg.progress;
        run.t0 = run.lastTick = chrono::steady_clock::now();
        run.deadline = run.t0 + chrono::duration_cast<chrono::steady_clock::duration>(
                                     chrono::duration<double>(cfg.timeoutSec));
        FractionalResult cur = fractionalGreedy(inst, strategy, run);
        if (cur.status != ST_OK) { res = cur; break; }
        times.push_back(run.elapsedUs());
        res = cur;
    }
    res.runs = attempts;
    if (!times.empty()) {
        double sum = 0;
        for (double t : times) sum += t;
        res.avgUs = sum / times.size();
    }
    return res;
}

static Result runOne(int id, const Instance& inst, const Config& cfg) {
    Result res;
    if (id < 3 && (ll)inst.items.size() > cfg.maxExhaustiveN) {
        res.algo = ALGO_IDS[id];
        res.status = ST_SKIPPED;
        res.note = "item count exceeds exhaustive limit " + to_string(cfg.maxExhaustiveN);
        return res;
    }
    if (id == 3 && inst.items.size() > 1000) {
        res.algo = ALGO_IDS[id];
        res.status = ST_SKIPPED;
        res.note = "item count exceeds the safe top-down recursion limit";
        return res;
    }
    Run run;
    run.progress = cfg.progress;
    vector<double> times;
    int attempts = 0;

    for (int rep = 0; rep < cfg.repeats; rep++) {
        attempts++;
        run.t0 = run.lastTick = chrono::steady_clock::now();
        run.deadline = run.t0 + chrono::duration_cast<chrono::steady_clock::duration>(
                                     chrono::duration<double>(cfg.timeoutSec));
        run.timedOut = false;
        Result cur;
        try {
            switch (id) {
                case 0: cur = knapsackDfsRec(inst, run); break;
                case 1: cur = knapsackDfsIter(inst, run); break;
                case 2: cur = knapsackBfs(inst, run); break;
                case 3: cur = dpTopDown(inst, run); break;
                default: cur = dpBottomUp(inst, run); break;
            }
        } catch (bad_alloc&) {
            cur.algo = ALGO_IDS[id];
            cur.status = ST_OOM;
            cur.note = "allocation failed";
        }
        if (cur.status != ST_OK) { res = cur; break; }
        times.push_back(run.elapsedUs());
        res = cur;
        if (cfg.progress) fprintf(stderr, "\r\x1b[2K");
    }
    if (cfg.progress) fprintf(stderr, "\r\x1b[2K");

    if (res.status == ST_OK) {
        string why;
        if (!verifyItems(inst, res, why)) {
            res.status = ST_ERROR;
            res.note = why;
        }
    }
    res.runs = attempts;
    if (!times.empty()) {
        double sum = 0;
        for (double t : times) sum += t;
        res.avgUs = sum / times.size();
    }
    return res;
}

static int refIndex(const vector<Result>& res) {
    for (int cand : {4, 3})
        if (cand < (int)res.size() && res[cand].status == ST_OK) return cand;
    for (int k = 0; k < (int)res.size(); k++)
        if (res[k].status == ST_OK) return k;
    return -1;
}

static void printItemsLine(const vector<int>& sel) {
    printf("  selected items (0-based): ");
    if (sel.empty()) printf("none");
    for (size_t k = 0; k < sel.size(); k++) printf("%d%s", sel[k], k + 1 < sel.size() ? " " : "");
    printf("\n");
}

static void printSingle(const Instance& inst, const Result& r) {
    printf("\n%s on %s (n=%lld, W=%lld)\n", r.algo.c_str(), inst.name.c_str(),
           (ll)inst.items.size(), inst.W);
    printf("  status: %s", paintStatus(r.status).c_str());
    if (r.status == ST_OK) {
        printf("   optimal value: %s", green(fmtNum(r.value)).c_str());
        printf("\n  runs: %d, avg time: %s", r.runs, fmtTime(r.avgUs).c_str());
        printf("\n  nodes: %s, est. memory: %s", fmtNum(r.nodes).c_str(), fmtBytes(r.memBytes).c_str());
        printf("\n  items taken: %zu (total weight %lld / %lld)",
               r.items.size(), itemsWeight(inst, r.items), inst.W);
        printf("\n");
        printItemsLine(r.items);
    } else {
        printf("\n");
        if (!r.note.empty()) printf("  %s\n", r.note.c_str());
        printf("  %s\n", dimTxt("no value reported: the run did not finish").c_str());
    }
}

static string fmtLongDouble(long double value) {
    char buf[64];
    snprintf(buf, sizeof buf, "%.6Lf", value);
    return buf;
}

static void printFractionalComparison(const Instance& inst,
                                      const FractionalResult results[3]) {
    printf("\n%s  (n=%lld, W=%lld)\n", boldTxt(inst.name).c_str(),
           (ll)inst.items.size(), inst.W);
    printf("%-20s %-14s %14s %14s %11s\n",
           "strategy", "status", "value", "time", "memory");
    printf("%s\n", string(75, '-').c_str());
    for (int i = 0; i < 3; i++) {
        const FractionalResult& r = results[i];
        string st = pad(paintStatus(r.status), 14);
        string val = r.status == ST_OK ? padL(fmtLongDouble(r.value), 14) : padL("-", 14);
        string tm = r.status == ST_OK ? padL(fmtTime(r.avgUs), 11) : padL("-", 11);
        string mem = r.status == ST_OK ? padL(fmtBytes(r.memBytes), 11) : padL("-", 11);
        printf("%-20s %s %s %s %s\n", pad(r.algo, 20).c_str(), st.c_str(),
               val.c_str(), tm.c_str(), mem.c_str());
        if (!r.note.empty() && r.status != ST_OK)
            printf("  %s\n", dimTxt("-> " + r.note).c_str());
    }
    for (int i = 0; i < 3; i++) {
        const FractionalResult& r = results[i];
        if (r.status != ST_OK) continue;
        printf("  %-20s ", r.algo.c_str());
        if (r.selections.empty()) printf("none");
        for (size_t k = 0; k < r.selections.size(); k++) {
            const FractionalSelection& s = r.selections[k];
            printf("%d:%.6Lf%s", s.index, s.fraction,
                   k + 1 < r.selections.size() ? ";" : "");
        }
        printf("\n");
    }
}

static void printComparison(const Instance& inst, const vector<Result>& res) {
    int ref = refIndex(res);
    printf("\n%s  (n=%lld, W=%lld)\n", boldTxt(inst.name).c_str(), (ll)inst.items.size(), inst.W);

    printf("%-11s %-14s %9s %-8s %11s %11s %13s\n",
           "algorithm", "status", "value", "check", "time", "memory", "nodes");
    printf("%s\n", string(81, '-').c_str());

    for (const Result& r : res) {
        string check = "-";
        if (r.status == ST_OK && ref >= 0) {
            if (r.value == res[ref].value) check = green("OK");
            else check = red("MISMATCH");
        }
        string val = r.status == ST_OK ? padL(fmtNum(r.value), 9) : padL("-", 9);
        string st  = pad(paintStatus(r.status), 14);
        string mem = r.status == ST_OK ? padL(fmtBytes(r.memBytes), 11) : padL("-", 11);
        string tm  = r.status == ST_OK ? padL(fmtTime(r.avgUs), 11) : padL("-", 11);
        string nd  = r.status == ST_OK ? padL(fmtNum(r.nodes), 13) : padL("-", 13);
        printf("%-11s %s %s %-8s %s %s %s\n",
               pad(r.algo, 11).c_str(), st.c_str(), val.c_str(), check.c_str(),
               tm.c_str(), mem.c_str(), nd.c_str());
        if (!r.note.empty() && r.status != ST_OK)
            printf("  %s\n", dimTxt("-> " + r.note).c_str());
    }
    if (ref >= 0) {
        const Result& rr = res[ref];
        printf("%s reference: %s\n", dimTxt("(check vs)").c_str(), rr.algo.c_str());
        printf("  selected items: ");
        if (rr.items.empty()) printf("none");
        for (size_t k = 0; k < rr.items.size(); k++)
            printf("%d%s", rr.items[k], k + 1 < rr.items.size() ? " " : "");
        printf("  %s\n", dimTxt("(weight " + to_string(itemsWeight(inst, rr.items)) + "/" +
                                 to_string(inst.W) + ")").c_str());

        bool diff = false;
        for (const Result& r : res)
            if (r.status == ST_OK && r.items != rr.items) diff = true;
        if (diff) {
            printf("  %s\n", yellow("several optimal sets exist, per algorithm:").c_str());
            for (const Result& r : res) {
                if (r.status != ST_OK) continue;
                printf("    %-9s: ", r.algo.c_str());
                if (r.items.empty()) printf("none");
                for (size_t k = 0; k < r.items.size(); k++)
                    printf("%d%s", r.items[k], k + 1 < r.items.size() ? " " : "");
                printf("\n");
            }
        }
    } else {
        printf("%s\n", yellow("no algorithm finished on this instance").c_str());
    }
}

struct Row {
    string instance;
    ll n = 0, W = 0;
    Result res[5];
};

static bool ran(const Result& r) { return !r.algo.empty(); }

static string csvItemField(const vector<int>& sel) {
    string s = "\"";
    for (size_t k = 0; k < sel.size(); k++) s += to_string(sel[k]) + (k + 1 < sel.size() ? ";" : "");
    return s + "\"";
}

static string csvField(const string& field) {
    string escaped = "\"";
    for (char ch : field) {
        if (ch == '"') escaped += '"';
        escaped += ch;
    }
    return escaped + "\"";
}

static string resultCheck(const Result& result, int ref, const Result results[5]) {
    if (result.status != ST_OK || ref < 0) return "";
    return result.value == results[ref].value ? "OK" : "MISMATCH";
}

static bool writeCsv(const vector<Row>& rows, const string& path) {
    ofstream out(path);
    if (!out) { printf("%s\n", red("cannot write " + path).c_str()); return false; }
    out << "instance,n,W,algorithm,status,check,reference_value,value,items,runs,avg_time_us,nodes,mem_bytes,note\n";
    for (const Row& row : rows) {
        int ref = refIndex(vector<Result>(begin(row.res), end(row.res)));
        for (int a = 0; a < 5; a++) {
            if (!ran(row.res[a])) continue;
            const Result& r = row.res[a];
            out << csvField(row.instance) << "," << row.n << "," << row.W << "," << ALGO_IDS[a] << ",";
            out << statusStr(r.status) << "," << resultCheck(r, ref, row.res) << ",";
            out << (ref >= 0 ? to_string(row.res[ref].value) : "") << ",";
            out << (r.status == ST_OK ? to_string(r.value) : "") << ",";
            out << (r.status == ST_OK ? csvItemField(r.items) : "\"\"") << ",";
            out << r.runs << ",";
            out << (r.status == ST_OK ? to_string((ll)(r.avgUs + 0.5)) : "") << ",";
            out << r.nodes << "," << r.memBytes << "," << csvField(r.note) << "\n";
        }
    }
    if (!out) { printf("%s\n", red("failed while writing " + path).c_str()); return false; }
    printf("results written to %s\n", boldTxt(path).c_str());
    return true;
}

static bool writeTextReport(const vector<Row>& rows, const string& path) {
    ofstream out(path);
    if (!out) { printf("%s\n", red("cannot write " + path).c_str()); return false; }
    out << "instance\tn\tW\talgorithm\tstatus\tcheck\treference_value\tvalue\titems\truns\tavg_time_us\tnodes\tmem_bytes\tnote\n";
    for (const Row& row : rows) {
        int ref = refIndex(vector<Result>(begin(row.res), end(row.res)));
        for (int a = 0; a < 5; a++) {
            if (!ran(row.res[a])) continue;
            const Result& r = row.res[a];
            out << row.instance << '\t' << row.n << '\t' << row.W << '\t' << ALGO_IDS[a] << '\t'
                << statusStr(r.status) << '\t' << resultCheck(r, ref, row.res) << '\t'
                << (ref >= 0 ? to_string(row.res[ref].value) : "") << '\t'
                << (r.status == ST_OK ? to_string(r.value) : "") << '\t';
            if (r.status == ST_OK)
                for (size_t k = 0; k < r.items.size(); k++)
                    out << r.items[k] << (k + 1 < r.items.size() ? ";" : "");
            out << '\t' << r.runs << '\t'
                << (r.status == ST_OK ? to_string((ll)(r.avgUs + 0.5)) : "") << '\t'
                << r.nodes << '\t' << r.memBytes << '\t' << r.note << '\n';
        }
    }
    if (!out) { printf("%s\n", red("failed while writing " + path).c_str()); return false; }
    printf("text report written to %s\n", boldTxt(path).c_str());
    return true;
}

static bool writeReports(const vector<Row>& rows, const string& csvPath) {
    fs::path textPath(csvPath);
    textPath.replace_extension(".txt");
    bool csvOk = writeCsv(rows, csvPath);
    bool textOk = writeTextReport(rows, textPath.string());
    return csvOk && textOk;
}

static bool cmpOK(const Result& a, const Result& b) {
    return ran(a) && ran(b) && a.status == ST_OK && b.status == ST_OK;
}

static void printSummary(const vector<Row>& rows, const Config& cfg) {
    printf("\n%s\n", boldTxt("summary").c_str());
    printf("%s\n", string(60, '-').c_str());

    printf("largest instance solved (timeout %.3g s):\n", cfg.timeoutSec);
    for (int a = 0; a < 5; a++) {
        const Row* best = nullptr;
        for (const Row& row : rows)
            if (ran(row.res[a]) && row.res[a].status == ST_OK &&
                (!best || row.n > best->n || (row.n == best->n && row.W > best->W)))
                best = &row;
        if (best)
            printf("  %-11s %s (n=%lld, W=%lld)\n", pad(ALGO_IDS[a], 11).c_str(),
                   best->instance.c_str(), best->n, best->W);
        else
            printf("  %-11s none\n", pad(ALGO_IDS[a], 11).c_str());
    }

    int agree = 0, compared = 0;
    for (const Row& row : rows) {
        bool allRan = true;
        for (int a = 0; a < 5; a++) if (!ran(row.res[a])) allRan = false;
        if (!allRan) continue;
        int ref = refIndex(vector<Result>(begin(row.res), end(row.res)));
        if (ref < 0) continue;
        bool any = false;
        for (int a = 0; a < 5; a++)
            if (a != ref && row.res[a].status == ST_OK) { compared++; any = true; }
        if (any && row.res[ref].status == ST_OK)
            for (int a = 0; a < 5; a++)
                if (a != ref && row.res[a].status == ST_OK && row.res[a].value == row.res[ref].value)
                    agree++;
    }
    printf("optimal values: %d/%d (algorithm, instance) pairs match the reference\n", agree, compared);

    {
        double sumRatio = 0; int cnt = 0; double worst = 0;
        for (const Row& row : rows) {
            if (!cmpOK(row.res[0], row.res[1]) || row.res[0].avgUs < 1) continue;
            double ratio = row.res[1].avgUs / row.res[0].avgUs;
            sumRatio += ratio; cnt++;
            if (ratio > worst) worst = ratio;
        }
        if (cnt)
            printf("dfs-iter vs dfs-rec: same O(2^n), on average %.2fx slower here (max %.2fx) "
                   "(path copies + heap allocations)\n", sumRatio / cnt, worst);
    }

    {
        const Row* big = nullptr;
        for (const Row& row : rows)
            if (cmpOK(row.res[0], row.res[2]) &&
                (!big || row.n > big->n || (row.n == big->n && row.W > big->W)))
                big = &row;
        if (big) {
            double ratio = (double)big->res[2].memBytes / (double)big->res[0].memBytes;
            printf("memory at n=%lld: dfs-rec %s vs bfs %s (%.0fx more: queue holds whole levels)\n",
                   big->n, fmtBytes(big->res[0].memBytes).c_str(),
                   fmtBytes(big->res[2].memBytes).c_str(), ratio);
        }
    }

    {
        int firstBadN = -1; string who;
        int bestExN = -1, bestDpN = -1;
        for (const Row& row : rows) {
            bool exOk = ran(row.res[0]) && ran(row.res[1]) && ran(row.res[2]) &&
                        row.res[0].status == ST_OK && row.res[1].status == ST_OK && row.res[2].status == ST_OK;
            bool dpOk = ran(row.res[3]) && ran(row.res[4]) &&
                        row.res[3].status == ST_OK && row.res[4].status == ST_OK;
            if (exOk && row.n > bestExN) bestExN = (int)row.n;
            if (dpOk && row.n > bestDpN) bestDpN = (int)row.n;
            if (!exOk && (firstBadN < 0 || row.n < firstBadN)) {
                for (int a = 0; a < 3; a++)
                    if (row.res[a].status != ST_OK) { who = string(ALGO_IDS[a]) + " " + statusStr(row.res[a].status); break; }
                firstBadN = (int)row.n;
            }
        }
        if (firstBadN >= 0) {
            printf("exhaustive search becomes impractical at n=%d (%s); DP still solved n=%d\n",
                   firstBadN, who.c_str(), bestDpN);
        } else {
            printf("exhaustive search solved everything up to n=%d within the timeout\n", bestExN);
        }

        double logSum = 0; int cnt = 0;
        for (const Row& row : rows) {
            if (!cmpOK(row.res[0], row.res[4]) || row.res[0].avgUs < 1) continue;
            logSum += log(row.res[0].avgUs / row.res[4].avgUs);
            cnt++;
        }
        if (cnt)
            printf("dp-bottom is ~%.0fx faster than dfs-rec on the %d common instances (geometric mean)\n",
                   exp(logSum / cnt), cnt);
    }

    {
        bool shown = false;
        for (const Row& row : rows) {
            for (int a : {3, 4}) {
                if (ran(row.res[a]) && row.res[a].status == ST_OOM) {
                    printf("dp with large W: %s (n=%lld, W=%lld) -> %s\n",
                           row.instance.c_str(), row.n, row.W,
                           row.res[a].note.empty() ? "table too big" : row.res[a].note.c_str());
                    shown = true;
                }
            }
        }
        if (!shown)
            printf("dp with large W: no OOM observed here (n*W stayed within the table budget)\n");
    }
}

struct FractionalRow {
    string instance;
    ll n = 0, W = 0;
    FractionalResult res[3];
};

static string fractionalSelectionsField(const FractionalResult& r) {
    ostringstream out;
    out << "\"";
    for (size_t k = 0; k < r.selections.size(); k++) {
        const FractionalSelection& s = r.selections[k];
        out << s.index << ":" << fixed << setprecision(6) << s.fraction;
        if (k + 1 < r.selections.size()) out << ";";
    }
    out << "\"";
    return out.str();
}

static string fractionalValueText(long double value) {
    ostringstream out;
    out << fixed << setprecision(6) << value;
    return out.str();
}

static bool writeFractionalReports(const vector<FractionalRow>& rows, const string& csvPath) {
    ofstream out(csvPath);
    if (!out) { printf("%s\n", red("cannot write " + csvPath).c_str()); return false; }
    out << "instance,n,W,algorithm,status,value,items_fractions,runs,avg_time_us,nodes,mem_bytes,note\n";
    for (const FractionalRow& row : rows) {
        for (int a = 0; a < 3; a++) {
            const FractionalResult& r = row.res[a];
            if (r.algo.empty()) continue;
            out << csvField(row.instance) << "," << row.n << "," << row.W << ",";
            out << r.algo << "," << statusStr(r.status) << ",";
            if (r.status == ST_OK) out << fractionalValueText(r.value) << ",";
            else out << ",";
            if (r.status == ST_OK) out << fractionalSelectionsField(r);
            else out << "\"\"";
            out << "," << r.runs << ",";
            if (r.status == ST_OK) out << fixed << setprecision(3) << r.avgUs;
            out << "," << r.nodes << "," << r.memBytes << "," << csvField(r.note) << "\n";
        }
    }
    if (!out) { printf("%s\n", red("failed while writing " + csvPath).c_str()); return false; }
    printf("fractional results written to %s\n", boldTxt(csvPath).c_str());

    fs::path textPath(csvPath);
    textPath.replace_extension(".txt");
    ofstream txt(textPath);
    if (!txt) { printf("%s\n", red("cannot write " + textPath.string()).c_str()); return false; }
    txt << "instance\tn\tW\talgorithm\tstatus\tvalue\titems_fractions\truns\tavg_time_us\tnodes\tmem_bytes\tnote\n";
    for (const FractionalRow& row : rows) {
        for (int a = 0; a < 3; a++) {
            const FractionalResult& r = row.res[a];
            if (r.algo.empty()) continue;
            txt << row.instance << '\t' << row.n << '\t' << row.W << '\t' << r.algo << '\t'
                << statusStr(r.status) << '\t';
            if (r.status == ST_OK) txt << fractionalValueText(r.value);
            txt << '\t';
            if (r.status == ST_OK) {
                for (size_t k = 0; k < r.selections.size(); k++) {
                    const FractionalSelection& s = r.selections[k];
                    txt << s.index << ":" << fixed << setprecision(6) << s.fraction;
                    if (k + 1 < r.selections.size()) txt << ";";
                }
            }
            txt << '\t' << r.runs << '\t';
            if (r.status == ST_OK) txt << fixed << setprecision(3) << r.avgUs;
            txt << '\t' << r.nodes << '\t' << r.memBytes << '\t' << r.note << '\n';
        }
    }
    printf("fractional text report written to %s\n", boldTxt(textPath.string()).c_str());
    return true;
}

static void printFractionalSummary(const vector<FractionalRow>& rows) {
    printf("\n%s\n", boldTxt("fractional knapsack summary").c_str());
    long double largestRatioValue = 0;
    long double largestValueValue = 0;
    long double largestWeightValue = 0;
    int ratioHigher = 0, valueHigher = 0, weightHigher = 0, common = 0;
    for (const FractionalRow& row : rows) {
        if (row.res[0].status != ST_OK || row.res[1].status != ST_OK || row.res[2].status != ST_OK)
            continue;
        common++;
        largestRatioValue += row.res[2].value;
        largestValueValue += row.res[0].value;
        largestWeightValue += row.res[1].value;
        if (row.res[2].value > row.res[0].value) ratioHigher++;
        if (row.res[0].value > row.res[2].value) valueHigher++;
        if (row.res[1].value > row.res[2].value) weightHigher++;
    }
    printf("fractional ratio instances solved: %d\n", common);
    printf("  instances where ratio beats highest-value: %d\n", ratioHigher);
    printf("  instances where highest-value beats ratio: %d\n", valueHigher);
    printf("  instances where lowest-weight beats ratio: %d\n", weightHigher);
    printf("  total reported value: ratio=%s, value=%s, weight=%s\n",
           fmtLongDouble(largestRatioValue).c_str(),
           fmtLongDouble(largestValueValue).c_str(),
           fmtLongDouble(largestWeightValue).c_str());
}

static void runFractionalBatch(const vector<Instance>& list, const Config& cfg,
                               vector<FractionalRow>& rows) {
    for (size_t k = 0; k < list.size(); k++) {
        const Instance& inst = list[k];
        if (cfg.progress)
            fprintf(stderr, "\r[fractional %zu/%zu] %s", k + 1, list.size(), inst.name.c_str());
        FractionalRow row;
        row.instance = inst.name;
        row.n = (ll)inst.items.size();
        row.W = inst.W;
        for (int s = 0; s < 3; s++)
            row.res[s] = runFractionalOne(inst, (FractionalStrategy)s, cfg);
        rows.push_back(row);
    }
    if (cfg.progress) fprintf(stderr, "\n");
    printFractionalSummary(rows);
}

static void runBatch(const vector<Instance>& list, const Config& cfg, vector<Row>& rows) {
    for (size_t k = 0; k < list.size(); k++) {
        const Instance& inst = list[k];
        if (cfg.progress)
            fprintf(stderr, "\r[%zu/%zu] %s", k + 1, list.size(), inst.name.c_str());
        Row row;
        row.instance = inst.name;
        row.n = (ll)inst.items.size();
        row.W = inst.W;
        for (int a = 0; a < 5; a++) {
            row.res[a] = runOne(a, inst, cfg);
        }
        rows.push_back(row);
    }
    if (cfg.progress) fprintf(stderr, "\n");
    printf("%zu instance(s) processed\n", list.size());
    printSummary(rows, cfg);
}

static Instance randomInstance(int n, ll W, ll maxV, unsigned seed) {
    mt19937 rng(seed);
    Instance inst;
    inst.name = "random_n" + to_string(n) + "_seed" + to_string(seed);
    inst.W = W;
    for (int i = 0; i < n; i++)
        inst.items.push_back({ (ll)(rng() % maxV + 1), (ll)(rng() % (W ? W : 1) + 1) });
    return inst;
}

static int selftest(int count) {
    Config cfg;
    cfg.timeoutSec = 5;
    cfg.repeats = 1;
    mt19937 rng(2024);
    int fails = 0;
    printf("selftest: %d random instances, comparing all algorithms to dp-bottom...\n", count);
    for (int t = 0; t < count; t++) {
        int n = 1 + (int)(rng() % 14);
        ll W = rng() % 90;
        Instance inst = randomInstance(n, W, 100, rng());
        vector<Result> res;
        for (int a = 0; a < 5; a++) res.push_back(runOne(a, inst, cfg));
        if (res[4].status != ST_OK) {
            printf("  dp-bottom failed on n=%d W=%lld ?!\n", n, W);
            fails++;
            continue;
        }
        for (int a = 0; a < 4; a++) {

            bool bad = res[a].status != ST_OK || res[a].value != res[4].value;
            if (bad) {
                fails++;
                printf("  FAIL n=%d W=%lld: %s gave", n, W, ALGO_IDS[a]);
                if (res[a].status != ST_OK) printf(" %s", statusStr(res[a].status).c_str());
                else printf(" %lld (dp-bottom: %lld)", res[a].value, res[4].value);
                printf("\n");
            }
        }
        if (t % 50 == 49) printf("  %d/%d ok\n", t + 1, count);
    }
    if (fails == 0) printf("%s\n", green("selftest passed: all algorithms agree").c_str());
    else printf("%s\n", red(to_string(fails) + " failures").c_str());
    return fails ? 1 : 0;
}

static ll askInt(const string& prompt, ll def) {
    printf("%s [%lld]: ", prompt.c_str(), def);
    string line;
    getline(cin, line);
    if (line.empty()) return def;
    try { return stoll(line); } catch (...) { return def; }
}

static double askDouble(const string& prompt, double def) {
    printf("%s [%.3g]: ", prompt.c_str(), def);
    string line;
    getline(cin, line);
    if (line.empty()) return def;
    string value = trim(line);
    try {
        size_t used = 0;
        double parsed = stod(value, &used);
        if (used == value.size() && parsed > 0 &&
            parsed <= numeric_limits<double>::max())
            return parsed;
    } catch (const exception&) {
    }
    fprintf(stderr, "invalid positive number; keeping %.3g\n", def);
    return def;
}

static void menu(Config& cfg) {
    vector<Instance> loaded;
    int current = -1;
    vector<Row> rows;
    vector<FractionalRow> fractionalRows;
    bool stop = false;

    while (!stop) {
        printf("\n");
        if (current >= 0)
            printf("current: %s (n=%lld, W=%lld)\n", loaded[current].name.c_str(),
                   (ll)loaded[current].items.size(), loaded[current].W);
        else
            printf("no instance loaded\n");
        printf("%s\n", dimTxt("timeout " + to_string(cfg.timeoutSec) + "s | " +
                               to_string(cfg.repeats) + " runs/algorithm | items read as \"value weight\"" +
                               string(cfg.swapOrder ? " [swapped]" : "")).c_str());
        printf("  1) load instance file(s)\n");
        printf("  2) run one algorithm\n");
        printf("  3) run all algorithms (comparison table)\n");
        printf("%s\n", blue("  4) batch: test all instances in a folder").c_str());
        printf("  5) generate a random instance (quick tests)\n");
        printf("  6) settings\n");
        printf("  7) export results.csv\n");
        printf("  8) run fractional knapsack strategies (comparison table)\n");
        printf("  9) run fractional knapsack batch in a folder\n");
        printf("  0) quit\n");
        printf("> ");

        int choice;
        if (!(cin >> choice)) { cin.clear(); cin.ignore(10000, '\n'); continue; }
        cin.ignore(10000, '\n');

        if (choice == 1) {
            printf("file, directory, or instances CSV: ");
            string path;
            getline(cin, path);
            if (path.empty()) continue;
            loaded.clear();
            current = -1;
            if (!fs::is_directory(path) && fs::path(path).extension() == ".csv") {
                printf("items CSV file: ");
                string itemsPath;
                getline(cin, itemsPath);
                if (itemsPath.empty()) continue;

                vector<Instance> dataset;
                bool detected = false;
                string err;
                bool parsed = parseDatasetPair(path, itemsPath, cfg.swapOrder,
                                               dataset, detected, err);
                if (!parsed) {
                    printf("%s\n", red(err).c_str());
                    continue;
                }
                if (!detected) {
                    printf("%s\n", red("could not recognize the paired dataset CSV headers").c_str());
                    continue;
                }
                loaded = std::move(dataset);
                current = loaded.empty() ? -1 : 0;
                printf("loaded %zu dataset instance(s)\n", loaded.size());
                continue;
            }
            vector<string> paths;
            if (fs::is_directory(path)) {
                for (auto& e : fs::directory_iterator(path))
                    if (e.is_regular_file() && e.path().extension() == ".txt")
                        paths.push_back(e.path().string());
                sort(paths.begin(), paths.end());
            } else {
                paths.push_back(path);
            }
            for (const string& p : paths) {
                Instance inst;
                string err;
                if (parseInstance(p, cfg.swapOrder, inst, err)) {
                    printf("loaded %s: n=%lld, W=%lld\n", inst.name.c_str(),
                           (ll)inst.items.size(), inst.W);
                    loaded.push_back(inst);
                    if (current < 0) current = (int)loaded.size() - 1;
                } else {
                    printf("%s\n", red(err).c_str());
                }
            }
        } else if (choice == 2) {
            if (current < 0) { printf("load an instance first\n"); continue; }
            printf("algorithms:\n");
            for (int a = 0; a < 5; a++) printf("  %d) %s (%s)\n", a + 1, ALGO_IDS[a], ALGO_LONG[a]);
            printf("> ");
            int a;
            if (!(cin >> a)) { cin.clear(); cin.ignore(10000, '\n'); continue; }
            cin.ignore(10000, '\n');
            if (a < 1 || a > 5) continue;
            Result r = runOne(a - 1, loaded[current], cfg);
            printSingle(loaded[current], r);
            Row row;
            row.instance = loaded[current].name;
            row.n = (ll)loaded[current].items.size();
            row.W = loaded[current].W;
            row.res[a - 1] = r;
            rows.push_back(row);
        } else if (choice == 3) {
            if (current < 0) { printf("load an instance first\n"); continue; }
            Row row;
            row.instance = loaded[current].name;
            row.n = (ll)loaded[current].items.size();
            row.W = loaded[current].W;
            for (int a = 0; a < 5; a++) row.res[a] = runOne(a, loaded[current], cfg);
            printComparison(loaded[current], vector<Result>(begin(row.res), end(row.res)));
            rows.push_back(row);
        } else if (choice == 4) {
            printf("dataset or instances folder: ");
            string path;
            getline(cin, path);
            if (path.empty()) continue;
            vector<Instance> list;
            string err;
            if (!appendInputPath(path, cfg.swapOrder, list, err)) {
                printf("%s\n", red(err).c_str());
                continue;
            }
            if (list.empty()) { printf("nothing loaded\n"); continue; }
            runBatch(list, cfg, rows);
            writeReports(rows, cfg.csvPath);
            vector<FractionalRow> batchFractional;
            runFractionalBatch(list, cfg, batchFractional);
            fs::path fractionalPath(cfg.csvPath);
            fractionalPath.replace_filename("fractional_" + fractionalPath.filename().string());
            writeFractionalReports(batchFractional, fractionalPath.string());
        } else if (choice == 5) {
            ll n = askInt("number of items", 20);
            ll W = askInt("capacity W", 100);
            ll mv = askInt("max item value", 100);
            ll sd = askInt("seed", (ll)time(nullptr));
            Instance inst = randomInstance((int)n, W, mv, (unsigned)sd);
            printf("generated %s: n=%lld, W=%lld\n", inst.name.c_str(),
                   (ll)inst.items.size(), inst.W);
            loaded.push_back(inst);
            current = (int)loaded.size() - 1;
        } else if (choice == 6) {
            cfg.timeoutSec = askDouble("timeout per algorithm (s)", cfg.timeoutSec);
            ll repeats = askInt("repetitions per algorithm", cfg.repeats);
            ll maxExhaustiveN = askInt("maximum items for exhaustive algorithms", cfg.maxExhaustiveN);
            if (repeats > 0 && repeats <= numeric_limits<int>::max())
                cfg.repeats = (int)repeats;
            else
                fprintf(stderr, "repetitions must be positive; keeping %d\n", cfg.repeats);
            if (maxExhaustiveN >= 0 && maxExhaustiveN <= numeric_limits<int>::max())
                cfg.maxExhaustiveN = (int)maxExhaustiveN;
            else
                fprintf(stderr, "maximum item count cannot be negative; keeping %d\n", cfg.maxExhaustiveN);
            printf("read items as \"weight value\" instead of \"value weight\"? [y/N]: ");
            string line;
            getline(cin, line);
            if (!line.empty() && (line[0] == 'y' || line[0] == 'Y')) cfg.swapOrder = true;
            else if (!line.empty()) cfg.swapOrder = false;
        } else if (choice == 7) {
            if (rows.empty()) { printf("no results yet\n"); continue; }
            printf("CSV output path [%s]: ", cfg.csvPath.c_str());
            string line;
            getline(cin, line);
            if (!line.empty()) cfg.csvPath = line;
            writeReports(rows, cfg.csvPath);
        } else if (choice == 8) {
            if (current < 0) { printf("load an instance first\n"); continue; }
            FractionalResult results[3];
            for (int s = 0; s < 3; s++)
                results[s] = runFractionalOne(loaded[current], (FractionalStrategy)s, cfg);
            printFractionalComparison(loaded[current], results);
            FractionalRow row;
            row.instance = loaded[current].name;
            row.n = (ll)loaded[current].items.size();
            row.W = loaded[current].W;
            for (int s = 0; s < 3; s++) row.res[s] = results[s];
            fractionalRows.push_back(row);
        } else if (choice == 9) {
            printf("dataset or instances folder: ");
            string path;
            getline(cin, path);
            if (path.empty()) continue;
            vector<Instance> list;
            string err;
            if (!appendInputPath(path, cfg.swapOrder, list, err)) {
                printf("%s\n", red(err).c_str());
                continue;
            }
            if (list.empty()) { printf("nothing loaded\n"); continue; }
            runFractionalBatch(list, cfg, fractionalRows);
            fs::path fractionalPath(cfg.csvPath);
            fractionalPath.replace_filename("fractional_" + fractionalPath.filename().string());
            writeFractionalReports(fractionalRows, fractionalPath.string());
        } else if (choice == 0) {
            stop = true;
        }
    }
}

static void usage() {
    printf("knapsack - 0/1 and fractional knapsack algorithms\n\n");
    printf("  knapsack                     interactive menu\n");
    printf("  knapsack DATASET_FOLDER      test 0/1 and fractional algorithms\n");
    printf("  knapsack instances.csv items.csv  test a paired CSV dataset\n");
    printf("                                  fractional output: fractional_<CSV-name>\n\n");
    printf("options:\n");
    printf("  -t SEC     timeout per algorithm (default 0.1)\n");
    printf("  -r N       repetitions for timing (default 1)\n");
    printf("  --max-exhaustive N  run exhaustive algorithms only up to N items (default 20)\n");
    printf("  -o FILE    output CSV path; a matching TXT report is also written\n");
    printf("  --swap     read items as \"weight value\" instead of \"value weight\"\n");
    printf("  -p         force the progress line (normally only on a terminal)\n");
    printf("  --no-color disable colors\n");
    printf("  --selftest N   randomized cross-check of the 5 algorithms\n");
    printf("  -h         this help\n");
}

int main(int argc, char** argv) {
    Config cfg;
    vector<string> paths;
    int selftestN = 0;
    bool noColor = false, forceProgress = false;

    for (int i = 1; i < argc; i++) {
        string a = argv[i];
        if (a == "-h" || a == "--help") { usage(); return 0; }
        else if (a == "-t" && i + 1 < argc) cfg.timeoutSec = atof(argv[++i]);
        else if (a == "-r" && i + 1 < argc) cfg.repeats = atoi(argv[++i]);
        else if (a == "--max-exhaustive" && i + 1 < argc) cfg.maxExhaustiveN = atoi(argv[++i]);
        else if (a == "-o" && i + 1 < argc) cfg.csvPath = argv[++i];
        else if (a == "--swap") cfg.swapOrder = true;
        else if (a == "-p") forceProgress = true;
        else if (a == "--no-color") noColor = true;
        else if (a == "--selftest" && i + 1 < argc) selftestN = atoi(argv[++i]);
        else paths.push_back(a);
    }

    if (!(cfg.timeoutSec > 0) || cfg.timeoutSec > numeric_limits<double>::max() ||
        cfg.repeats < 1 || cfg.maxExhaustiveN < 0) {
        fprintf(stderr, "timeout and repetitions must be positive; exhaustive limit cannot be negative\n");
        return 2;
    }

    char* nc = getenv("NO_COLOR");
    if (!noColor && !(nc && nc[0]) && isatty(STDOUT_FILENO)) g_color = true;
    cfg.progress = forceProgress || isatty(STDERR_FILENO);

    if (selftestN > 0) return selftest(selftestN);

    if (paths.empty()) {
        menu(cfg);
        return 0;
    }

    vector<Instance> list;
    bool datasetPair = false;
    string datasetError;
    bool datasetLoaded = true;
    if (paths.size() == 2)
        datasetLoaded = parseDatasetPair(paths[0], paths[1], cfg.swapOrder,
                                         list, datasetPair, datasetError);
    if (!datasetLoaded) {
        printf("%s\n", red(datasetError).c_str());
        return 1;
    }
    if (!datasetPair) {
        for (const string& p : paths) {
            string err;
            if (!appendInputPath(p, cfg.swapOrder, list, err)) {
                printf("%s\n", red(err).c_str());
                return 1;
            }
        }
    }
    if (list.empty()) { printf("%s\n", red("no usable instance file").c_str()); return 1; }

    printf("%s\n", dimTxt(to_string(list.size()) + " instance(s), timeout " +
                          to_string(cfg.timeoutSec) + "s, " + to_string(cfg.repeats) +
                          " run(s) per algorithm, exhaustive limit " +
                          to_string(cfg.maxExhaustiveN) + " items").c_str());
    vector<Row> rows;
    runBatch(list, cfg, rows);
    bool reportsOk = writeReports(rows, cfg.csvPath);

    vector<FractionalRow> fractionalRows;
    runFractionalBatch(list, cfg, fractionalRows);
    fs::path fractionalPath(cfg.csvPath);
    fractionalPath.replace_filename("fractional_" + fractionalPath.filename().string());
    bool fractionalOk = writeFractionalReports(fractionalRows, fractionalPath.string());
    return (reportsOk && fractionalOk) ? 0 : 1;
}
