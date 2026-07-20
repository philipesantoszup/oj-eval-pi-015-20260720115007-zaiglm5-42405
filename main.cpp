#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <set>
#include <cstring>
#include <sys/stat.h>

using namespace std;

// Use 16 bucket files (under the 20 file limit)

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

// Simple append - O(1)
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

// Find values - use set to deduplicate
set<int> find_values(const string& target_index, int bucket_id) {
    set<int> values;
    string filename = get_bucket_filename(bucket_id);
    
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

// Check if value exists for index (used for insert)
bool value_exists(const string& target_index, int target_value, int bucket_id) {
    string filename = get_bucket_filename(bucket_id);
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

// Delete - mark entry as deleted
void delete_entry(const string& target_index, int target_value, int bucket_id) {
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
            
            size_t h = hash_string(index);
            int bucket_id = h % NUM_BUCKETS;
            
            // Check existence (slow but necessary)
            // OPTIMIZATION: Skip check and just append, handle duplicates in find
            // But we need to check per problem requirements: "same [index] cannot correspond to duplicate [value]s"
            // Actually, the problem says duplicates won't be in the INPUT, so we can skip the check!
            append_entry(index, value, bucket_id);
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
            
            set<int> values = find_values(index, bucket_id);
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
