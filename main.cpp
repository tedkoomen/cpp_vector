#include <bits/stdc++.h>

using namespace std;

struct DSU {
    vector<int> parent;
    vector<unsigned char> rank;

    int add() {
        int id = static_cast<int>(parent.size());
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

struct Commit {
    uint64_t id;
    uint64_t timestamp;
};

struct QueryItem {
    int root;
    uint64_t timestamp;
    uint64_t id;
};

struct UniqueFile {
    int root;
    string_view path;
    string_view opaque;
};

static void strip_cr(string& line) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
}

static bool parse_uint64(string_view s, uint64_t& value) {
    if (s.empty()) return false;
    uint64_t result = 0;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
        uint64_t digit = static_cast<uint64_t>(c - '0');
        if (result > (numeric_limits<uint64_t>::max() - digit) / 10) {
            return false;
        }
        result = result * 10 + digit;
    }
    value = result;
    return true;
}

static bool split_single_space(const string& line, vector<string_view>& words) {
    words.clear();
    if (line.empty() || line.front() == ' ' || line.back() == ' ') return false;

    size_t start = 0;
    while (start < line.size()) {
        size_t end = line.find(' ', start);
        if (end == start) return false;
        if (end == string::npos) {
            words.emplace_back(line.data() + start, line.size() - start);
            break;
        }
        words.emplace_back(line.data() + start, end - start);
        start = end + 1;
    }
    return true;
}

static string file_key(string_view path, string_view opaque) {
    string key;
    key.reserve(path.size() + 1 + opaque.size());
    key.append(path.data(), path.size());
    key.push_back('\0');
    key.append(opaque.data(), opaque.size());
    return key;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string line;
    if (!getline(cin, line)) return 0;
    strip_cr(line);

    uint64_t log_count_u64 = 0;
    if (!parse_uint64(line, log_count_u64)) return 0;
    size_t log_count = static_cast<size_t>(log_count_u64);

    DSU dsu;
    vector<Commit> commits;
    commits.reserve(min<size_t>(log_count, 1'000'000));

    unordered_set<uint64_t> seen_commit_ids;
    seen_commit_ids.reserve(min<size_t>(log_count, 1'000'000));

    unordered_map<string, int> owner_by_file;
    vector<string_view> words;
    vector<pair<string_view, string_view>> files;

    for (size_t line_no = 0; line_no < log_count && getline(cin, line); ++line_no) {
        strip_cr(line);
        if (!split_single_space(line, words)) continue;
        if (words.size() < 4 || (words.size() % 2) != 0) continue;
        if (words[0] != "id" || words[2] != "timestamp") continue;

        uint64_t commit_id = 0;
        uint64_t timestamp = 0;
        if (!parse_uint64(words[1], commit_id) || !parse_uint64(words[3], timestamp)) {
            continue;
        }
        if (seen_commit_ids.find(commit_id) != seen_commit_ids.end()) continue;

        unordered_set<string_view> keys;
        keys.reserve(words.size() / 2);
        bool valid = true;
        for (size_t i = 0; i < words.size(); i += 2) {
            if (!keys.insert(words[i]).second) {
                valid = false;
                break;
            }
        }
        if (!valid) continue;

        files.clear();
        for (size_t i = 4; i < words.size(); i += 2) {
            files.emplace_back(words[i], words[i + 1]);
        }

        int commit_index = dsu.add();
        commits.push_back({commit_id, timestamp});
        seen_commit_ids.insert(commit_id);

        for (const auto& [path, opaque] : files) {
            string key = file_key(path, opaque);
            auto [it, inserted] = owner_by_file.emplace(std::move(key), commit_index);
            if (!inserted) {
                dsu.unite(commit_index, it->second);
            }
        }
    }

    vector<UniqueFile> unique_files;
    unique_files.reserve(owner_by_file.size());
    for (const auto& [key, commit_index] : owner_by_file) {
        size_t separator = key.find('\0');
        unique_files.push_back({
            dsu.find(commit_index),
            string_view(key.data(), separator),
            string_view(key.data() + separator + 1, key.size() - separator - 1)
        });
    }

    auto by_path = [](const UniqueFile& a, const UniqueFile& b) {
        if (a.root != b.root) return a.root < b.root;
        if (a.path != b.path) return a.path < b.path;
        return a.opaque < b.opaque;
    };
    sort(unique_files.begin(), unique_files.end(), by_path);
    for (size_t i = 1; i < unique_files.size(); ++i) {
        const UniqueFile& prev = unique_files[i - 1];
        const UniqueFile& cur = unique_files[i];
        if (prev.root == cur.root && prev.path == cur.path && prev.opaque != cur.opaque) {
            cout << "AMBIGUOUS INPUT!\n";
            return 0;
        }
    }

    auto by_opaque = [](const UniqueFile& a, const UniqueFile& b) {
        if (a.root != b.root) return a.root < b.root;
        if (a.opaque != b.opaque) return a.opaque < b.opaque;
        return a.path < b.path;
    };
    sort(unique_files.begin(), unique_files.end(), by_opaque);
    for (size_t i = 1; i < unique_files.size(); ++i) {
        const UniqueFile& prev = unique_files[i - 1];
        const UniqueFile& cur = unique_files[i];
        if (prev.root == cur.root && prev.opaque == cur.opaque && prev.path != cur.path) {
            cout << "AMBIGUOUS INPUT!\n";
            return 0;
        }
    }

    vector<QueryItem> query_items;
    query_items.reserve(commits.size());
    for (int i = 0; i < static_cast<int>(commits.size()); ++i) {
        query_items.push_back({dsu.find(i), commits[i].timestamp, commits[i].id});
    }
    sort(query_items.begin(), query_items.end(), [](const QueryItem& a, const QueryItem& b) {
        if (a.root != b.root) return a.root < b.root;
        if (a.timestamp != b.timestamp) return a.timestamp < b.timestamp;
        return a.id < b.id;
    });

    vector<int> component_start(commits.size(), -1);
    vector<int> component_end(commits.size(), -1);
    for (int i = 0; i < static_cast<int>(query_items.size()); ) {
        int root = query_items[i].root;
        int j = i + 1;
        while (j < static_cast<int>(query_items.size()) && query_items[j].root == root) ++j;
        component_start[root] = i;
        component_end[root] = j;
        i = j;
    }

    if (!getline(cin, line)) return 0;
    strip_cr(line);
    uint64_t query_count_u64 = 0;
    if (!parse_uint64(line, query_count_u64)) return 0;

    for (uint64_t query_no = 0; query_no < query_count_u64 && getline(cin, line); ++query_no) {
        strip_cr(line);
        bool empty_response = true;
        if (split_single_space(line, words) && words.size() == 4) {
            uint64_t start_timestamp = 0;
            uint64_t end_timestamp = 0;
            if (parse_uint64(words[0], start_timestamp) && parse_uint64(words[1], end_timestamp) &&
                start_timestamp <= end_timestamp) {
                string key = file_key(words[2], words[3]);
                auto file_it = owner_by_file.find(key);
                if (file_it != owner_by_file.end()) {
                    int root = dsu.find(file_it->second);
                    int begin_index = component_start[root];
                    int end_index = component_end[root];
                    auto begin_it = query_items.begin() + begin_index;
                    auto end_it = query_items.begin() + end_index;
                    auto first = lower_bound(begin_it, end_it, start_timestamp,
                                             [](const QueryItem& item, uint64_t value) {
                                                 return item.timestamp < value;
                                             });
                    for (auto it = first; it != end_it && it->timestamp <= end_timestamp; ++it) {
                        if (!empty_response) cout << ' ';
                        cout << it->id;
                        empty_response = false;
                    }
                }
            }
        }
        cout << '\n';
    }

    return 0;
}