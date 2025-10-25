#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <bitset>
#include <iomanip>
#include <chrono>
#include <openssl/sha.h>
#include <cstdint>

using namespace std;

// ============== 1. AUTOMATE CELLULAIRE =================

vector<int> evolve(const vector<int>& state, int rule) {
    vector<int> next(state.size());
    size_t n = state.size();
    for (size_t i = 0; i < n; ++i) {
        int left  = (i == 0)     ? state[n - 1] : state[i - 1];
        int self  = state[i];
        int right = (i == n - 1) ? state[0]     : state[i + 1];
        int pattern = (left << 2) | (self << 1) | right;
        next[i] = (rule >> pattern) & 1;
    }
    return next;
}

// Convertir texte en bits
vector<int> text_to_bits(const string& input) {
    vector<int> bits;
    for (unsigned char c : input) {
        bitset<8> b(c);
        for (int i = 7; i >= 0; --i)
            bits.push_back(b[i]);
    }
    return bits;
}

// Fonction AC_HASH
string ac_hash(const string& input, uint32_t rule, size_t steps) {
    vector<int> state = text_to_bits(input);
    for (size_t i = 0; i < steps; ++i)
        state = evolve(state, rule);

    string hash_bits;
    for (size_t i = 0; i < 256; ++i)
        hash_bits += (state[i % state.size()] ? '1' : '0');

    stringstream ss;
    for (int i = 0; i < 256; i += 4) {
        string nibble = hash_bits.substr(i, 4);
        int val = stoi(nibble, nullptr, 2);
        ss << hex << val;
    }
    return ss.str();
}

// ============== 2. SHA256 CLASSIQUE ====================
string sha256(const string& input) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256((unsigned char*)input.c_str(), input.size(), hash);
    stringstream ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; ++i)
        ss << hex << setw(2) << setfill('0') << (int)hash[i];
    return ss.str();
}

// ============== 3. BLOCKCHAIN CLASSES ==================

enum HashMode { SHA256_MODE, AC_MODE };

class Block {
public:
    int index;
    string data;
    string previousHash;
    string hash;
    long long timestamp;
    int nonce;

    Block(int idx, const string& d, const string& prev)
        : index(idx), data(d), previousHash(prev), nonce(0) {
        timestamp = chrono::duration_cast<chrono::milliseconds>(
            chrono::system_clock::now().time_since_epoch()).count();
    }

    string calculateHash(HashMode mode) const {
        string blockData = to_string(index) + previousHash + data +
                           to_string(timestamp) + to_string(nonce);
        if (mode == AC_MODE)
            return ac_hash(blockData, 30, 100);
        else
            return sha256(blockData);
    }

    void mineBlock(int difficulty, HashMode mode) {
        string target(difficulty, '0');
        do {
            nonce++;
            hash = calculateHash(mode);
        } while (hash.substr(0, difficulty) != target);

        cout << "Block mined (" 
             << (mode == AC_MODE ? "AC_HASH" : "SHA256")
             << "): " << hash.substr(0, 16) << "..." << endl;
    }
};

class Blockchain {
private:
    vector<Block> chain;
    int difficulty;
    HashMode mode;

public:
    Blockchain(HashMode m = SHA256_MODE, int diff = 4) 
        : mode(m), difficulty(diff) {
        chain.push_back(createGenesisBlock());
    }

    Block createGenesisBlock() {
        Block genesis(0, "Genesis Block", "0");
        genesis.hash = genesis.calculateHash(mode);
        return genesis;
    }

    Block getLatestBlock() const {
        return chain.back();
    }

    void addBlock(const string& data) {
        Block newBlock(chain.size(), data, getLatestBlock().hash);
        newBlock.mineBlock(difficulty, mode);
        chain.push_back(newBlock);
    }

    bool isChainValid() const {
        for (size_t i = 1; i < chain.size(); ++i) {
            const Block& current = chain[i];
            const Block& prev = chain[i - 1];

            if (current.hash != current.calculateHash(mode))
                return false;
            if (current.previousHash != prev.hash)
                return false;
        }
        return true;
    }

    void printChain() const {
        cout << "\n=== Blockchain (" 
             << (mode == AC_MODE ? "AC_HASH" : "SHA256")
             << ") ===" << endl;
        for (const auto& b : chain) {
            cout << "Block #" << b.index << " [hash=" 
                 << b.hash.substr(0, 16) << "..., prev=" 
                 << b.previousHash.substr(0, 16) << "...]" << endl;
        }
    }
};

// ===================== MAIN ===========================

int main() {
    int difficulty = 3;
    int numBlocks = 10;

    // ---------------- 4 Performance comparison ----------------
    auto measurePerformance = [&](HashMode mode) {
        Blockchain chain(mode, difficulty);

        long long totalTime = 0;
        long long totalIters = 0;

        for (int i = 0; i < numBlocks; ++i) {
            string data = "Block " + to_string(i);
            Block newBlock(i, data, chain.getLatestBlock().hash);

            auto start = chrono::high_resolution_clock::now();
            newBlock.mineBlock(difficulty, mode);
            auto end = chrono::high_resolution_clock::now();

            long long duration = chrono::duration_cast<chrono::milliseconds>(end - start).count();
            totalTime += duration;
            totalIters += newBlock.nonce;

            chain.addBlock(data);
        }

        cout << "\n=== Resume " << (mode == AC_MODE ? "AC_HASH" : "SHA256") << " ===\n";
        cout << "Temps moyen (ms): " << (totalTime / numBlocks) << endl;
        cout << "Iterations moyennes: " << (totalIters / numBlocks) << endl;
    };

    cout << "=== Comparaison des performances ===\n";
    measurePerformance(SHA256_MODE);
    measurePerformance(AC_MODE);

    // ---------------- 5 Avalanche Effect  ----------------
    auto count_bit_differences = [](const string& hex1, const string& hex2) {
        int diff = 0;
        for (size_t i = 0; i < hex1.size(); ++i) {
            int val1 = stoi(string(1, hex1[i]), nullptr, 16);
            int val2 = stoi(string(1, hex2[i]), nullptr, 16);
            int xored = val1 ^ val2;
            for (int j = 0; j < 4; ++j)
                if ((xored >> j) & 1) diff++;
        }
        return diff;
    };

    string h1 = ac_hash("hello", 30, 100);
    string h2 = ac_hash("hellp", 30, 100);

    int bit_diff = count_bit_differences(h1, h2);
    double percent_diff = (bit_diff / 256.0) * 100.0;

    cout << "\n=== AC_HASH Avalanche Test ===\n";
    cout << "Bits different: " << bit_diff << " / 256\n";
    cout << "Percentage difference: " << percent_diff << "%\n";

    // ---------------- Bit Distribution (Exercise 6) ----------------
    string sample_input = "Test input for bit distribution";
    string hash = ac_hash(sample_input, 30, 100);

    int ones_count = 0;
    for (char c : hash) {
        int val = stoi(string(1, c), nullptr, 16);
        for (int i = 0; i < 4; ++i)
            if ((val >> i) & 1) ones_count++;
    }

    double percent_ones = (ones_count / 256.0) * 100.0;

    cout << "\n=== AC_HASH Bit Distribution ===\n";
    cout << "Number of 1s: " << ones_count << " / 256\n";
    cout << "Percentage of 1s: " << percent_ones << "%\n";

    string input = "Test input for multiple rules";

    vector<int> rules = {30, 90, 110};

    cout << "\n=== Exercise 7: Multiple Rule Test ===\n";
    for (int r : rules) {
        auto start = chrono::high_resolution_clock::now();
        string hash = ac_hash(input, r, 100);
        auto end = chrono::high_resolution_clock::now();
        long long duration = chrono::duration_cast<chrono::microseconds>(end - start).count();

        cout << "Rule " << r << " -> Hash: " << hash << endl;
        cout << "Time (microseconds): " << duration << endl << endl;
    }

    return 0;
}
