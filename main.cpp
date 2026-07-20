#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cstring>
#include <sys/stat.h>

using namespace std;

const string DATA_FILE = "data.bin";
const int MAX_INDEX_LEN = 65;

// File format:
// Each record: value_len (4 bytes) + index_len (1 byte) + index + value (4 bytes) + deleted_flag (1 byte)
// value_len counts the number of values stored (for future use)
// Actually, simpler: each entry is:
// - index_len (1 byte)
// - index string (index_len bytes)
// - value (4 bytes)
// - deleted (1 byte, 0=active, 1=deleted)

struct Entry {
    char index[MAX_INDEX_LEN];
    int index_len;
    int value;
    bool deleted;
};

// Check if a file exists
inline bool file_exists(const string& filename) {
    struct stat buffer;
    return (stat(filename.c_str(), &buffer) == 0);
}

// Read all entries with matching index from file
vector<int> find_values(const string& target_index) {
    vector<int> values;
    
    if (!file_exists(DATA_FILE)) {
        return values;
    }
    
    ifstream file(DATA_FILE, ios::binary);
    if (!file.is_open()) {
        return values;
    }
    
    while (file.peek() != EOF) {
        unsigned char index_len;
        file.read(reinterpret_cast<char*>(&index_len), 1);
        
        if (file.eof()) break;
        if (file.fail()) break;
        
        if (index_len > MAX_INDEX_LEN) {
            break; // corrupted file
        }
        
        char index[MAX_INDEX_LEN];
        file.read(index, index_len);
        if (file.fail()) break;
        
        int value;
        file.read(reinterpret_cast<char*>(&value), sizeof(value));
        if (file.fail()) break;
        
        char deleted;
        file.read(&deleted, 1);
        if (file.fail()) break;
        
        if (!deleted) {
            string idx(index, index_len);
            if (idx == target_index) {
                values.push_back(value);
            }
        }
    }
    
    file.close();
    
    // Sort values in ascending order
    sort(values.begin(), values.end());
    return values;
}

// Insert a new entry
void insert_entry(const string& index, int value) {
    ofstream file(DATA_FILE, ios::binary | ios::app);
    if (!file.is_open()) {
        return;
    }
    
    unsigned char index_len = static_cast<unsigned char>(index.length());
    file.write(reinterpret_cast<char*>(&index_len), 1);
    file.write(index.c_str(), index_len);
    file.write(reinterpret_cast<char*>(&value), sizeof(value));
    char deleted = 0;
    file.write(&deleted, 1);
    
    file.close();
}

// Delete an entry (mark as deleted)
void delete_entry(const string& target_index, int target_value) {
    if (!file_exists(DATA_FILE)) {
        return;
    }
    
    fstream file(DATA_FILE, ios::in | ios::out | ios::binary);
    if (!file.is_open()) {
        return;
    }
    
    streampos pos;
    while (file.peek() != EOF) {
        pos = file.tellg();
        
        unsigned char index_len;
        file.read(reinterpret_cast<char*>(&index_len), 1);
        
        if (file.eof()) break;
        if (file.fail()) break;
        
        if (index_len > MAX_INDEX_LEN) {
            break;
        }
        
        char index[MAX_INDEX_LEN];
        file.read(index, index_len);
        if (file.fail()) break;
        
        int value;
        file.read(reinterpret_cast<char*>(&value), sizeof(value));
        if (file.fail()) break;
        
        char deleted;
        file.read(&deleted, 1);
        if (file.fail()) break;
        
        if (!deleted) {
            string idx(index, index_len);
            if (idx == target_index && value == target_value) {
                // Mark as deleted
                file.seekg(pos);
                file.seekp(pos);
                char del_flag = 1;
                // Rewrite the whole entry with deleted flag set
                file.write(reinterpret_cast<char*>(&index_len), 1);
                file.write(index, index_len);
                file.write(reinterpret_cast<char*>(&value), sizeof(value));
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
