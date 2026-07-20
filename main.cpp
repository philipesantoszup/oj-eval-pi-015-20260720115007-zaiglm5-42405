#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <set>
#include <cstring>
#include <sys/stat.h>
#include <unordered_map>
#include <list>

using namespace std;

const int NUM_BUCKETS = 16;
const int MAX_CACHED_BUCKETS = 4;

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

// LRU cache for buckets
list<int> lru_order;  // Most recently used at front
unordered_map<int, unordered_map<string, set<int>>> bucket_cache;

string get_bucket_filename(int bucket_id) {
    return "bucket" + to_string(bucket_id) + ".bin";
}

// Save a bucket to file
void save_bucket(int bucket_id) {
    auto it = bucket_cache.find(bucket_id);
    if (it == bucket_cache.end()) return;
    
    string filename = get_bucket_filename(bucket_id);
    FILE* f = fopen(filename.c_str(), "wb");
    if (!f) return;
    
    for (auto& p : it->second) {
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

// Load a bucket from file
void load_bucket(int bucket_id) {
    bucket_cache[bucket_id] = unordered_map<string, set<int>>();
    
    string filename = get_bucket_filename(bucket_id);
    if (!file_exists(filename)) return;
    
    FILE* f = fopen(filename.c_str(), "rb");
    if (!f) return;
    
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
}

// Touch a bucket (make it most recently used)
void touch_bucket(int bucket_id) {
    lru_order.remove(bucket_id);
    lru_order.push_front(bucket_id);
}

// Evict oldest bucket if cache is full
void evict_if_needed() {
    while (bucket_cache.size() > MAX_CACHED_BUCKETS) {
        int oldest_bucket = lru_order.back();
        lru_order.pop_back();
        
        save_bucket(oldest_bucket);
        bucket_cache.erase(oldest_bucket);
    }
}

// Ensure bucket is loaded
void ensure_bucket_loaded(int bucket_id) {
    if (bucket_cache.count(bucket_id)) {
        // Bucket is already cached, just update LRU
        touch_bucket(bucket_id);
        return;
    }
    
    // Need to load the bucket
    evict_if_needed();
    load_bucket(bucket_id);
    lru_order.push_front(bucket_id);
}

// Insert entry
void insert_entry(const string& index, int value, int bucket_id) {
    ensure_bucket_loaded(bucket_id);
    bucket_cache[bucket_id][index].insert(value);
}

// Find values
void find_values(const string& target_index, int bucket_id) {
    ensure_bucket_loaded(bucket_id);
    
    auto& bucket = bucket_cache[bucket_id];
    auto it = bucket.find(target_index);
    if (it == bucket.end() || it->second.empty()) {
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
    ensure_bucket_loaded(bucket_id);
    
    auto& bucket = bucket_cache[bucket_id];
    auto it = bucket.find(target_index);
    if (it != bucket.end()) {
        it->second.erase(target_value);
        if (it->second.empty()) {
            bucket.erase(it);
        }
    }
}

// Save all cached buckets
void save_all_buckets() {
    for (auto& cache_pair : bucket_cache) {
        save_bucket(cache_pair.first);
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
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
    
    // Save all cached buckets
    save_all_buckets();
    
    fflush(stdout);
    delete[] out_buf;
    
    return 0;
}
