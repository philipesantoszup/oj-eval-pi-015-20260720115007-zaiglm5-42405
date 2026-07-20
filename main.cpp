#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <set>
#include <cstring>
#include <sys/stat.h>

using namespace std;

// Use separate files for different purposes:
// - Data files (bucket0.bin - bucket15.bin): store entries
// - Index file (idx.bin): stores offset mapping for faster lookups

const int NUM_BUCKETS = 16;
const size_t INVALID_OFFSET = ~0ULL;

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

// Simple append entry
void append_entry(const string& index, int value, int bucket_id) {
    string filename = get_bucket_filename(bucket_id);
    FILE* f = fopen(filename.c_str(), "ab");
    if (!f) return;
    
    unsigned char index_len = static_cast<unsigned char>(index.length());
    fwrite(&index_len, 1, 1, f);
    fwrite(index.c_str(), 1, index_len, f);
    fwrite(&value, sizeof(value), 1, f);
    char deleted = 0;
    fwrite(&deleted, 1, 1, f);
    
    fclose(f);
}

// Find all values for an index - scan the file
void find_values(const string& target_index, int bucket_id) {
    string filename = get_bucket_filename(bucket_id);
    
    set<int> values;
    
    if (!file_exists(filename)) {
        cout << "null\n";
        return;
    }
    
    FILE* f = fopen(filename.c_str(), "rb");
    if (!f) {
        cout << "null\n";
        return;
    }
    
    char buf[100];
    
    while (1) {
        unsigned char index_len;
        if (fread(&index_len, 1, 1, f) != 1) break;
        if (index_len > 65) break;
        
        if (fread(buf, 1, index_len, f) != index_len) break;
        
        int value;
        if (fread(&value, sizeof(value), 1, f) != 1) break;
        
        char deleted;
        if (fread(&deleted, 1, 1, f) != 1) break;
        
        if (!deleted) {
            string idx(buf, index_len);
            if (idx == target_index) {
                values.insert(value);
            }
        }
    }
    
    fclose(f);
    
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

// Delete entry - scan and mark
void delete_entry(const string& target_index, int target_value, int bucket_id) {
    string filename = get_bucket_filename(bucket_id);
    if (!file_exists(filename)) return;
    
    FILE* f = fopen(filename.c_str(), "r+b");
    if (!f) return;
    
    char buf[100];
    
    while (1) {
        long pos = ftell(f);
        
        unsigned char index_len;
        if (fread(&index_len, 1, 1, f) != 1) break;
        if (index_len > 65) break;
        
        if (fread(buf, 1, index_len, f) != index_len) break;
        
        int value;
        if (fread(&value, sizeof(value), 1, f) != 1) break;
        
        char deleted;
        if (fread(&deleted, 1, 1, f) != 1) break;
        
        if (!deleted) {
            string idx(buf, index_len);
            if (idx == target_index && value == target_value) {
                fseek(f, pos + index_len + 1 + 4, SEEK_SET); // seek to deleted byte
                char del_flag = 1;
                fwrite(&del_flag, 1, 1, f);
                fclose(f);
                return;
            }
        }
    }
    
    fclose(f);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    // Enable fast output
    char* out_buf = new char[1 << 20];
    setvbuf(stdout, out_buf, _IOFBF, 1 << 20);
    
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
            
            find_values(index, bucket_id);
        }
    }
    
    fflush(stdout);
    delete[] out_buf;
    
    return 0;
}
