#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>
#include <sys/stat.h>
#include <set>

using namespace std;

// Store each index in a separate file
// File naming: use hash of index to get bucket, then within bucket use a set structure
// Max files: 20, so we use 16 buckets + 4 reserved

// Actually, let's use a different approach:
// Store all entries in one file, but maintain a sorted index structure at the beginning
// of the file for binary search

const string DATA_FILE = "data.bin";
const int MAX_FILES = 20;

inline bool file_exists(const string& filename) {
    struct stat buffer;
    return (stat(filename.c_str(), &buffer) == 0);
}

// Hash function for index -> filename
string index_to_filename(const string& index) {
    // Create deterministic filename from index
    // Use first char + hash to distribute
    size_t h = hash<string>{}(index);
    return "f" + to_string(h % 16) + ".bin";
}

// Read all values for an index from a file
set<int> read_values(const string& filename, const string& target_index) {
    set<int> values;
    
    if (!file_exists(filename)) return values;
    
    ifstream file(filename, ios::binary);
    if (!file.is_open()) return values;
    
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
        
        if (!deleted) {
            string idx(index_buf, index_len);
            if (idx == target_index) {
                values.insert(value);
            }
        }
    }
    file.close();
    return values;
}

// Check if (index, value) exists
bool check_exists(const string& filename, const string& target_index, int target_value) {
    if (!file_exists(filename)) return false;
    
    ifstream file(filename, ios::binary);
    if (!file.is_open()) return false;
    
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
        
        if (!deleted) {
            string idx(index_buf, index_len);
            if (idx == target_index && value == target_value) {
                file.close();
                return true;
            }
        }
    }
    file.close();
    return false;
}

// Append entry to file
void append_entry(const string& filename, const string& index, int value) {
    ofstream file(filename, ios::binary | ios::app);
    
    unsigned char index_len = static_cast<unsigned char>(index.length());
    file.write(reinterpret_cast<const char*>(&index_len), 1);
    file.write(index.c_str(), index_len);
    file.write(reinterpret_cast<const char*>(&value), sizeof(value));
    char deleted = 0;
    file.write(&deleted, 1);
    
    file.close();
}

// Mark entry as deleted in file
void mark_deleted(const string& filename, const string& target_index, int target_value) {
    if (!file_exists(filename)) return;
    
    fstream file(filename, ios::in | ios::out | ios::binary);
    if (!file.is_open()) return;
    
    while (file.peek() != EOF) {
        streampos pos = file.tellg();
        
        unsigned char index_len;
        file.read(reinterpret_cast<char*>(&index_len), 1);
        if (file.eof() || file.fail()) break;
        if (index_len > 65) break;
        
        char index_buf[66];
        file.read(index_buf, index_len);
        if (file.fail()) break;
        
        int val;
        file.read(reinterpret_cast<char*>(&val), sizeof(val));
        if (file.fail()) break;
        
        char deleted;
        file.read(&deleted, 1);
        if (file.fail()) break;
        
        if (!deleted) {
            string idx(index_buf, index_len);
            if (idx == target_index && val == target_value) {
                file.seekp(pos);
                char del_flag = 1;
                file.write(reinterpret_cast<char*>(&index_len), 1);
                file.write(index_buf, index_len);
                file.write(reinterpret_cast<const char*>(&val), sizeof(val));
                file.write(&del_flag, 1);
                file.flush();
                file.close();
                return;
            }
        }
    }
    file.close();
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
            
            string filename = index_to_filename(index);
            
            if (!check_exists(filename, index, value)) {
                append_entry(filename, index, value);
            }
        } else if (cmd == "delete") {
            string index;
            int value;
            cin >> index >> value;
            
            string filename = index_to_filename(index);
            mark_deleted(filename, index, value);
        } else if (cmd == "find") {
            string index;
            cin >> index;
            
            string filename = index_to_filename(index);
            set<int> values = read_values(filename, index);
            
            if (values.empty()) {
                cout << "null\n";
            } else {
                bool first = true;
                for (int v : values) {
                    if (!first) cout << " ";
                    cout << v;
                    first = false;
                }
                cout << "\n";
            }
        }
    }
    
    return 0;
}
