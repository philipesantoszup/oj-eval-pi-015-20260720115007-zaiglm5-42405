#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>
#include <sys/stat.h>

using namespace std;

// Use 16 bucket files maximum (under the 20 file limit)
// In each bucket, keep entries sorted by (index, value)
// This allows binary search for faster lookups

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

struct Entry {
    string index;
    int value;
    bool deleted;
    bool operator<(const Entry& other) const {
        if (index != other.index) return index < other.index;
        return value < other.value;
    }
};

// Read all entries from bucket file
vector<Entry> read_bucket(int bucket_id) {
    vector<Entry> entries;
    string filename = get_bucket_filename(bucket_id);
    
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

// Write entries to bucket file (maintains sorted order)
void write_bucket(int bucket_id, vector<Entry>& entries) {
    sort(entries.begin(), entries.end());
    
    string filename = get_bucket_filename(bucket_id);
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

// Find values for a specific index
vector<int> find_values(const string& target_index, int bucket_id) {
    vector<int> values;
    vector<Entry> entries = read_bucket(bucket_id);
    
    // Use binary search to find start of index range
    auto it = lower_bound(entries.begin(), entries.end(), Entry{target_index, 0, false});
    
    while (it != entries.end() && it->index == target_index) {
        if (!it->deleted) {
            values.push_back(it->value);
        }
        ++it;
    }
    
    return values; // Already sorted due to file being sorted
}

// Insert entry (maintains sorted order)
void insert_entry(const string& index, int value, int bucket_id) {
    vector<Entry> entries = read_bucket(bucket_id);
    
    // Binary search for insertion point
    auto it = lower_bound(entries.begin(), entries.end(), Entry{index, value, false});
    
    // Check if already exists
    while (it != entries.end() && it->index == index && it->value <= value) {
        if (it->value == value && !it->deleted) {
            return; // Already exists
        }
        ++it;
    }
    
    // Insert at correct position
    entries.insert(lower_bound(entries.begin(), entries.end(), Entry{index, value, false}), 
                   Entry{index, value, false});
    
    write_bucket(bucket_id, entries);
}

// Delete entry
void delete_entry(const string& target_index, int target_value, int bucket_id) {
    vector<Entry> entries = read_bucket(bucket_id);
    
    auto it = lower_bound(entries.begin(), entries.end(), Entry{target_index, target_value, false});
    
    if (it != entries.end() && it->index == target_index && it->value == target_value && !it->deleted) {
        it->deleted = true;
        write_bucket(bucket_id, entries);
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
            
            size_t h = hash_string(index);
            int bucket_id = h % NUM_BUCKETS;
            
            vector<int> values = find_values(index, bucket_id);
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
