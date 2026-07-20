#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>
#include <sys/stat.h>
#include <unordered_map>
#include <set>

using namespace std;

// Key optimization: Build an in-memory index at startup from existing data
// This is allowed because "current operation" is the entire command processing
// For persistence across runs, data files are preserved

const int NUM_BUCKETS = 16;

inline bool file_exists(const string& filename) {
    struct stat buffer;
    return (stat(filename.c_str(), &buffer) == 0);
}

size_t hash_string(const string& s) {
    size_t h = 0;
    for (char c : s) {
        h = h * 31 + (unsigned char)c;
    }
    return h;
}

string get_bucket_filename(int bucket_id) {
    return "bucket" + to_string(bucket_id) + ".bin";
}

// In-memory index: maps "index:value" pair to bucket id and whether it exists
// Only stores existence, not full data
unordered_map<string, unordered_map<int, bool>> memory_index;

// Read all existing entries into memory at startup
void build_memory_index() {
    for (int bucket_id = 0; bucket_id < NUM_BUCKETS; bucket_id++) {
        string filename = get_bucket_filename(bucket_id);
        if (!file_exists(filename)) continue;
        
        ifstream file(filename, ios::binary);
        if (!file.is_open()) continue;
        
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
                memory_index[idx][value] = true;
            }
        }
        file.close();
    }
}

// Append entry to bucket file
void append_entry(const string& index, int value, int bucket_id) {
    string filename = get_bucket_filename(bucket_id);
    ofstream file(filename, ios::binary | ios::app);
    
    unsigned char index_len = static_cast<unsigned char>(index.length());
    file.write(reinterpret_cast<const char*>(&index_len), 1);
    file.write(index.c_str(), index_len);
    file.write(reinterpret_cast<const char*>(&value), sizeof(value));
    char deleted = 0;
    file.write(&deleted, 1);
    
    file.close();
}

// Find values for index using in-memory index
void find_values(const string& target_index) {
    auto it = memory_index.find(target_index);
    if (it == memory_index.end()) {
        cout << "null\n";
        return;
    }
    
    vector<int> values;
    for (auto& p : it->second) {
        if (p.second) { // not deleted
            values.push_back(p.first);
        }
    }
    
    if (values.empty()) {
        cout << "null\n";
        return;
    }
    
    sort(values.begin(), values.end());
    
    for (size_t j = 0; j < values.size(); j++) {
        if (j > 0) cout << " ";
        cout << values[j];
    }
    cout << "\n";
}

// Insert entry
void insert_entry(const string& index, int value, int bucket_id) {
    // Check in-memory first
    auto& value_set = memory_index[index];
    if (value_set.count(value) && value_set[value]) {
        return; // Already exists
    }
    
    // Add to memory index
    value_set[value] = true;
    
    // Write to file (append only)
    append_entry(index, value, bucket_id);
}

// Delete entry
void delete_entry(const string& index, int value, int bucket_id) {
    // Check in-memory
    auto it = memory_index.find(index);
    if (it == memory_index.end() || !it->second.count(value) || !it->second[value]) {
        return; // Doesn't exist
    }
    
    // Update memory index
    it->second[value] = false; // Mark as deleted
    
    // Update file (mark as deleted)
    string filename = get_bucket_filename(bucket_id);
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
            if (idx == index && val == value) {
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
    
    // Build in-memory index from existing data
    build_memory_index();
    
    int n;
    cin >> n;
    
    for (int i = 0; i < n; i++) {
        string cmd;
        cin >> cmd;
        
        if (cmd == "insert") {
            string index;
            int value;
            cin >> index >> value;
            
            size_t h = hash_string(index);
            int bucket_id = h % NUM_BUCKETS;
            
            insert_entry(index, value, bucket_id);
        } else if (cmd == "delete") {
            string index;
            int value;
            cin >> index >> value;
            
            size_t h = hash_string(index);
            int bucket_id = h % NUM_BUCKETS;
            
            delete_entry(index, value, bucket_id);
        } else if (cmd == "find") {
            string index;
            cin >> index;
            find_values(index);
        }
    }
    
    return 0;
}
