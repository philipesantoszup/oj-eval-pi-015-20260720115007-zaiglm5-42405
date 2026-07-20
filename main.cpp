#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>
#include <sys/stat.h>

using namespace std;

const int NUM_BUCKETS = 16; // Max 20 files allowed

// Use separate files for each bucket
// File naming: bucket_0.bin, bucket_1.bin, etc.
// Each bucket file stores entries where hash(index) % NUM_BUCKETS == bucket_id

inline bool file_exists(const string& filename) {
    struct stat buffer;
    return (stat(filename.c_str(), &buffer) == 0);
}

size_t hash_string(const string& s) {
    size_t h = 0;
    for (char c : s) {
        h = h * 31 + c;
    }
    return h;
}

string get_bucket_filename(int bucket_id) {
    return "b" + to_string(bucket_id) + ".bin";
}

// Format in bucket file:
// - index_len (1 byte)
// - index (index_len bytes)
// - value (4 bytes)
// - deleted (1 byte)

vector<int> find_values_in_bucket(const string& target_index, int bucket_id) {
    vector<int> values;
    
    string filename = get_bucket_filename(bucket_id);
    if (!file_exists(filename)) {
        return values;
    }
    
    ifstream file(filename, ios::binary);
    if (!file.is_open()) {
        return values;
    }
    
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
                values.push_back(value);
            }
        }
    }
    
    file.close();
    sort(values.begin(), values.end());
    return values;
}

void append_to_bucket(const string& index, int value, int bucket_id) {
    string filename = get_bucket_filename(bucket_id);
    ofstream file(filename, ios::binary | ios::app);
    
    unsigned char index_len = static_cast<unsigned char>(index.length());
    file.write(reinterpret_cast<char*>(&index_len), 1);
    file.write(index.c_str(), index_len);
    file.write(reinterpret_cast<char*>(&value), sizeof(value));
    char deleted = 0;
    file.write(&deleted, 1);
    
    file.close();
}

bool entry_exists_in_bucket(const string& target_index, int target_value, int bucket_id) {
    string filename = get_bucket_filename(bucket_id);
    if (!file_exists(filename)) {
        return false;
    }
    
    ifstream file(filename, ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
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

void delete_from_bucket(const string& target_index, int target_value, int bucket_id) {
    string filename = get_bucket_filename(bucket_id);
    if (!file_exists(filename)) {
        return;
    }
    
    fstream file(filename, ios::in | ios::out | ios::binary);
    if (!file.is_open()) {
        return;
    }
    
    while (file.peek() != EOF) {
        streampos pos = file.tellg();
        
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
                // Mark as deleted
                file.seekp(pos);
                file.write(reinterpret_cast<char*>(&index_len), 1);
                file.write(index_buf, index_len);
                file.write(reinterpret_cast<char*>(&value), sizeof(value));
                char del_flag = 1;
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
            
            // Check if already exists
            if (!entry_exists_in_bucket(index, value, bucket_id)) {
                append_to_bucket(index, value, bucket_id);
            }
        } else if (cmd == "delete") {
            string index;
            int value;
            cin >> index >> value;
            
            size_t h = hash_string(index);
            int bucket_id = h % NUM_BUCKETS;
            
            delete_from_bucket(index, value, bucket_id);
        } else if (cmd == "find") {
            string index;
            cin >> index;
            
            size_t h = hash_string(index);
            int bucket_id = h % NUM_BUCKETS;
            
            vector<int> values = find_values_in_bucket(index, bucket_id);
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
