#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>
#include <sys/stat.h>

using namespace std;

// Organize with separate files per index prefix
// File naming: first 2 chars of index as file prefix
// Each file stores sorted (index, value) pairs

const string PREFIX = "f_";

inline bool file_exists(const string& filename) {
    struct stat buffer;
    return (stat(filename.c_str(), &buffer) == 0);
}

string get_filename(const string& index) {
    if (index.empty()) return PREFIX + "empty";
    // Use first 2 characters as bucket
    string prefix;
    if (index.length() >= 2) {
        prefix = index.substr(0, 2);
    } else {
        prefix = index + "_";
    }
    // Escape special characters
    string escaped;
    for (char c : prefix) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
            escaped += c;
        } else {
            escaped += "_" + to_string((int)(unsigned char)c) + "_";
        }
    }
    return PREFIX + escaped;
}

struct Entry {
    string index;
    int value;
    bool deleted;
};

// Read all entries from a file
vector<Entry> read_entries(const string& filename) {
    vector<Entry> entries;
    if (!file_exists(filename)) return entries;
    
    ifstream file(filename, ios::binary);
    if (!file.is_open()) return entries;
    
    while (file.peek() != EOF) {
        unsigned char index_len;
        file.read(reinterpret_cast<char*>(&index_len), 1);
        if (file.eof() || file.fail()) break;
        if (index_len > 65) break;
        
        char index_buf[66];
        file.read(index_buf, index_len);
        if (file.fail()) break;
        
        int value;
        file.read(reinterpret_cast<char*>(&value), sizeof(value));
        if (file.fail()) break;
        
        char deleted;
        file.read(&deleted, 1);
        if (file.fail()) break;
        
        entries.push_back({string(index_buf, index_len), value, deleted != 0});
    }
    file.close();
    return entries;
}

// Write entries to a file
void write_entries(const string& filename, const vector<Entry>& entries) {
    ofstream file(filename, ios::binary | ios::trunc);
    for (const auto& e : entries) {
        unsigned char index_len = static_cast<unsigned char>(e.index.length());
        file.write(reinterpret_cast<const char*>(&index_len), 1);
        file.write(e.index.c_str(), index_len);
        file.write(reinterpret_cast<const char*>(&e.value), sizeof(e.value));
        char deleted = e.deleted ? 1 : 0;
        file.write(&deleted, 1);
    }
    file.close();
}

// Find values for index (O(n) for file read, but memory efficient)
vector<int> find_values(const string& index) {
    vector<int> values;
    string filename = get_filename(index);
    vector<Entry> entries = read_entries(filename);
    
    for (const auto& e : entries) {
        if (!e.deleted && e.index == index) {
            values.push_back(e.value);
        }
    }
    sort(values.begin(), values.end());
    return values;
}

// Insert entry
void insert_entry(const string& index, int value) {
    string filename = get_filename(index);
    vector<Entry> entries = read_entries(filename);
    
    // Check if already exists
    for (const auto& e : entries) {
        if (!e.deleted && e.index == index && e.value == value) {
            return;
        }
    }
    
    entries.push_back({index, value, false});
    write_entries(filename, entries);
}

// Delete entry
void delete_entry(const string& index, int value) {
    string filename = get_filename(index);
    vector<Entry> entries = read_entries(filename);
    
    for (auto& e : entries) {
        if (!e.deleted && e.index == index && e.value == value) {
            e.deleted = true;
            write_entries(filename, entries);
            return;
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n;
    cin >> n;
    
    for (int i = 0; i < n; i++) {
        string cmd;
        cin >> cmd;
        
        if (cmd == "insert") {
            string index;
            int value;
            cin >> index >> value;
            insert_entry(index, value);
        } else if (cmd == "delete") {
            string index;
            int value;
            cin >> index >> value;
            delete_entry(index, value);
        } else if (cmd == "find") {
            string index;
            cin >> index;
            vector<int> values = find_values(index);
            if (values.empty()) {
                cout << "null\n";
            } else {
                for (size_t j = 0; j < values.size(); j++) {
                    if (j > 0) cout << " ";
                    cout << values[j];
                }
                cout << "\n";
            }
        }
    }
    
    return 0;
}
