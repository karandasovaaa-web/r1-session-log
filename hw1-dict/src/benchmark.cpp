#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <chrono>
#include <algorithm>
#include <random>
#include "hash_table.h"
#include "dictionary.h"

using namespace std;
using namespace std::chrono;

string random_string(int len, mt19937& gen) {
    string s;
    for (int i = 0; i < len; ++i) s += (char)('a' + gen() % 26);
    return s;
}

long long measure_hash(const vector<string>& keys) {
    // Прогрев
    {
        HashTable dict(FixedPolynomialHash{});
        for (const auto& k : keys) dict.insert(k, 1);
        for (const auto& k : keys) { long long v; dict.find(k, v); }
    }
    vector<long long> times;
    for (int rep = 0; rep < 7; ++rep) {
        auto start = high_resolution_clock::now();
        HashTable dict(FixedPolynomialHash{});
        for (const auto& k : keys) dict.insert(k, 1);
        for (const auto& k : keys) { long long v; dict.find(k, v); }
        times.push_back(duration_cast<microseconds>(high_resolution_clock::now() - start).count());
    }
    sort(times.begin(), times.end());
    return times[times.size() / 2];
}

long long measure_bst(const vector<string>& keys) {
    // Прогрев
    {
        BinarySearchTree dict;
        for (const auto& k : keys) dict.insert(k, 1);
        for (const auto& k : keys) { long long v; dict.find(k, v); }
    }
    vector<long long> times;
    for (int rep = 0; rep < 7; ++rep) {
        auto start = high_resolution_clock::now();
        BinarySearchTree dict;
        for (const auto& k : keys) dict.insert(k, 1);
        for (const auto& k : keys) { long long v; dict.find(k, v); }
        times.push_back(duration_cast<microseconds>(high_resolution_clock::now() - start).count());
    }
    sort(times.begin(), times.end());
    return times[times.size() / 2];
}

long long measure_tree(const vector<string>& keys) {
    // Прогрев
    {
        RedBlackTree dict;
        for (const auto& k : keys) dict.insert(k, 1);
        for (const auto& k : keys) { long long v; dict.find(k, v); }
    }
    vector<long long> times;
    for (int rep = 0; rep < 7; ++rep) {
        auto start = high_resolution_clock::now();
        RedBlackTree dict;
        for (const auto& k : keys) dict.insert(k, 1);
        for (const auto& k : keys) { long long v; dict.find(k, v); }
        times.push_back(duration_cast<microseconds>(high_resolution_clock::now() - start).count());
    }
    sort(times.begin(), times.end());
    return times[times.size() / 2];
}

int main(int argc, char* argv[]) {
    if (argc < 4) return 1;
    int N = stoi(argv[1]);
    string load_type = argv[2];
    string out_file = argv[3];
    vector<string> keys;
    mt19937 gen(42);

    if (load_type == "random") {
        for (int i = 0; i < N; ++i) keys.push_back(random_string(10, gen));
    } else if (load_type == "sorted") {
        for (int i = 0; i < N; ++i) {
            string s = to_string(i);
            while (s.length() < 10) s = "0" + s;
            keys.push_back(s);
        }
    } else if (load_type == "collisions") {
        ifstream in("collisions.txt");
        string k;
        while (in >> k && keys.size() < N) keys.push_back(k);
        while (keys.size() < N) keys.push_back("0");
    } else {
        return 1;
    }

    long long t_hash = measure_hash(keys);
    long long t_bst = measure_bst(keys);
    long long t_tree = measure_tree(keys);

    ofstream out(out_file, ios::app);
    out << N << "," << load_type << "," << t_hash << "," << t_bst << "," << t_tree << "\n";
    cout << "N=" << N << " " << load_type << " | hash=" << t_hash << " | bst=" << t_bst << " | tree=" << t_tree << "\n";
    return 0;
}