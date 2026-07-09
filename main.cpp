#include <bits/stdc++.h>
using namespace std;

struct DSU {
    vector<int> parent;
    vector<unsigned char> rank;

    int add() {
        int id = (int)parent.size();
        parent.push_back(id);
        rank.push_back(0);
        return id;
    }

    int find(int x) {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    }

    void unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return;
        if (rank[a] < rank[b]) swap(a, b);
        parent[b] = a;
        if (rank[a] == rank[b]) ++rank[a];
    }
};

bool to_u64(const string& s, uint64_t& x) {
    if (s.empty()) return false;
    x = 0;
    for (char c : s) {
        if (!isdigit((unsigned char)c)) return false;
        uint64_t d = c - '0';
        if (x > (numeric_limits<uint64_t>::max() - d) / 10) return false;
        x = x * 10 + d;
    }
    return true;
}

vector<string> words(string line) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    vector<string> w;
    stringstream ss(line);
    for (string s; ss >> s; ) w.push_back(s);
    return w;
}

string key(const string& a, const string& b) {
    return a + '\0' + b;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string line;
    if (!getline(cin, line)) return 0;
    auto first = words(line);
    uint64_t n = 0;
    if (first.size() != 1 || !to_u64(first[0], n)) return 0;

    DSU dsu;
    vector<pair<uint64_t, uint64_t>> commits;     // {timestamp, id}
    unordered_set<uint64_t> seen_ids;
    unordered_map<string, int> owner;             // path+'\0'+opaque -> commit index

    for (uint64_t i = 0; i < n && getline(cin, line); ++i) {
        auto w = words(line);
        if (w.size() < 4 || w.size() % 2 || w[0] != "id" || w[2] != "timestamp") continue;

        uint64_t id, ts;
        if (!to_u64(w[1], id) || !to_u64(w[3], ts) || seen_ids.count(id)) continue;

        unordered_set<string> keys;
        bool ok = true;
        for (size_t j = 0; j < w.size(); j += 2) ok &= keys.insert(w[j]).second;
        if (!ok) continue;

        int ci = dsu.add();
        commits.push_back({ts, id});
        seen_ids.insert(id);

        for (size_t j = 4; j < w.size(); j += 2) {
            auto [it, inserted] = owner.emplace(key(w[j], w[j + 1]), ci);
            if (!inserted) dsu.unite(ci, it->second);
        }
    }

    map<pair<int, string>, string> path_to_opaque;
    map<pair<int, string>, string> opaque_to_path;
    for (auto& [k, ci] : owner) {
        size_t z = k.find('\0');
        string path = k.substr(0, z), opaque = k.substr(z + 1);
        int root = dsu.find(ci);

        auto p = make_pair(root, path);
        auto o = make_pair(root, opaque);
        if ((path_to_opaque.count(p) && path_to_opaque[p] != opaque) ||
            (opaque_to_path.count(o) && opaque_to_path[o] != path)) {
            cout << "AMBIGUOUS INPUT!\n";
            return 0;
        }
        path_to_opaque[p] = opaque;
        opaque_to_path[o] = path;
    }

    unordered_map<int, vector<pair<uint64_t, uint64_t>>> by_repo;
    for (int i = 0; i < (int)commits.size(); ++i) {
        by_repo[dsu.find(i)].push_back(commits[i]);
    }
    for (auto& [_, v] : by_repo) sort(v.begin(), v.end());

    if (!getline(cin, line)) return 0;
    auto qline = words(line);
    uint64_t q = 0;
    if (qline.size() != 1 || !to_u64(qline[0], q)) return 0;

    while (q-- && getline(cin, line)) {
        auto w = words(line);
        uint64_t lo, hi;
        bool first_out = true;

        if (w.size() == 4 && to_u64(w[0], lo) && to_u64(w[1], hi) && lo <= hi) {
            auto it = owner.find(key(w[2], w[3]));
            if (it != owner.end()) {
                auto& v = by_repo[dsu.find(it->second)];
                pair<uint64_t, uint64_t> start = {lo, 0};
                auto p = lower_bound(v.begin(), v.end(), start);
                for (; p != v.end() && p->first <= hi; ++p) {
                    if (!first_out) cout << ' ';
                    cout << p->second;
                    first_out = false;
                }
            }
        }
        cout << '\n';
    }

    return 0;
}