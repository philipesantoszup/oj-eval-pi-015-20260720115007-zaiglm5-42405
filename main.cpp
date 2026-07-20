#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <set>
#include <cstring>
#include <sys/stat.h>
#include <map>

using namespace std;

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

// In-memory cache for each bucket
// Maps index -> set of values
map<string, set<int>> bucket_cache[NUM_BUCKETS];
bool cache_loaded[NUM_BUCKETS] = {false};

string get_bucket_filename(int bucket_id) {
    return "bucket" + to_string(bucket_id) + ".bin";
}

// Load bucket into memory
void load_bucket(int bucket_id) {
    if (cache_loaded[bucket_id]) return;
    
    string filename = get_bucket_filename(bucket_id);
    if (!file_exists(filename)) {
        cache_loaded[bucket_id] = true;
        return;
    }
    
    FILE* f = fopen(filename.c_str(), "rb");
    if (!f) {
        cache_loaded[bucket_id] = true;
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
            bucket_cache[bucket_id][idx].insert(value);
        }
    }
    
    fclose(f);
    cache_loaded[bucket_id] = true;
}

// Save bucket to file
void save_bucket(int bucket_id) {
    if (!cache_loaded[bucket_id]) return;
    
    string filename = get_bucket_filename(bucket_id);
    FILE* f = fopen(filename.c_str(), "wb");
    if (!f) return;
    
    for (auto& p : bucket_cache[bucket_id]) {
        for (int value : p.second) {
            unsigned char index_len = static_cast<unsigned char>(p.first.length());
            fwrite(&index_len, 1, 1, f);
            fwrite(p.first.c_str(), 1, index_len, f);
            fwrite(&value, sizeof(value), 1, f);
            char deleted = 0;
            fwrite(&deleted, 1, 1, f);
        }
    }
    
    fclose(f);
}

// Insert entry
void insert_entry(const string& index, int value, int bucket_id) {
    load_bucket(bucket_id);
    bucket_cache[bucket_id][index].insert(value);
}

// Find values
void find_values(const string& target_index, int bucket_id) {
    load_bucket(bucket_id);
    
    auto it = bucket_cache[bucket_id].find(target_index);
    if (it == bucket_cache[bucket_id].end() || it->second.empty()) {
        cout << "null\n";
    } else {
        bool first = true;
        for (int v : it->second) {
            if (!first) cout << " ";
            cout << v;
            first = false;
        }
        cout << "\n";
    }
}

// Delete entry
void delete_entry(const string& target_index, int target_value, int bucket_id) {
    load_bucket(bucket_id);
    
    auto it = bucket_cache[bucket_id].find(target_index);
    if (it != bucket_cache[bucket_id].end()) {
        it->second.erase(target_value);
        if (it->second.empty()) {
            bucket_cache[bucket_id].erase(it);
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    // Fast output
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
            
            find_values(index, bucket_id);
        }
    }
    
    // Save all loaded buckets
    for (int i = 0; i < NUM_BUCKETS; i++) {
        if (cache_loaded[i]) {
            save_bucket(i);
        }
    }
    
    fflush(stdout);
    delete[] out_buf;
    
    return 0;
}
