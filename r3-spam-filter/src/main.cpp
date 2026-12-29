#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <map>
#include <random>
#include <cstdint>
#include <limits>
#include <utility>
#include <chrono>
#include <cmath>

#include "hash_table.h"
#include "heap.h"

using namespace std;

struct TrainItem {
    string label;
    int line;
    vector<int> words;
};

struct QueryItem {
    string text;
    vector<int> words;
};

struct InputLine {
    int number;
    string text;
};

// ------------------------------------------------------------
// Удаление пробелов, табуляции и CR по краям строки
// ------------------------------------------------------------
string trim(const string& s) {
    size_t first = 0;
    size_t last = s.size();
    while (first < last && (s[first] == ' ' || s[first] == '\t' || s[first] == '\r')) ++first;
    while (last > first && (s[last - 1] == ' ' || s[last - 1] == '\t' || s[last - 1] == '\r')) --last;
    return s.substr(first, last - first);
}

// ------------------------------------------------------------
// Проверка ASCII-символов
// ------------------------------------------------------------
bool is_ascii_letter(unsigned char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}
bool is_ascii_digit(unsigned char c) {
    return c >= '0' && c <= '9';
}

// ------------------------------------------------------------
// Токенизация с поддержкой UTF-8 (кириллица)
// ------------------------------------------------------------
vector<string> tokenize(const string& text) {
    vector<string> result;
    string current;

    auto finish_word = [&]() {
        if (!current.empty()) {
            result.push_back(current);
            current.clear();
        }
    };

    size_t i = 0;
    while (i < text.size()) {
        unsigned char c = static_cast<unsigned char>(text[i]);

        if (is_ascii_digit(c)) {
            current.push_back(static_cast<char>(c));
            ++i;
            continue;
        }

        if (is_ascii_letter(c)) {
            if (c >= 'A' && c <= 'Z') c = static_cast<unsigned char>(c + ('a' - 'A'));
            current.push_back(static_cast<char>(c));
            ++i;
            continue;
        }

        // Кириллица UTF-8: D0 или D1
        if ((c == 0xD0 || c == 0xD1) && i + 1 < text.size()) {
            unsigned char next = static_cast<unsigned char>(text[i + 1]);
            bool valid = false;
            string normalized;

            if (c == 0xD0) {
                if (next >= 0xB0 && next <= 0xBF) {
                    valid = true;
                    normalized.push_back(static_cast<char>(0xD0));
                    normalized.push_back(static_cast<char>(next));
                }
                else if (next >= 0x90 && next <= 0x9F) {
                    valid = true;
                    normalized.push_back(static_cast<char>(0xD0));
                    normalized.push_back(static_cast<char>(next + 0x20));
                }
                else if (next >= 0xA0 && next <= 0xAF) {
                    valid = true;
                    normalized.push_back(static_cast<char>(0xD1));
                    normalized.push_back(static_cast<char>(next - 0x20));
                }
                else if (next == 0x81) {
                    valid = true;
                    normalized.push_back(static_cast<char>(0xD1));
                    normalized.push_back(static_cast<char>(0x91));
                }
            }
            else {
                if (next >= 0x80 && next <= 0x8F) {
                    valid = true;
                    normalized.push_back(static_cast<char>(0xD1));
                    normalized.push_back(static_cast<char>(next));
                }
                else if (next == 0x91) {
                    valid = true;
                    normalized.push_back(static_cast<char>(0xD1));
                    normalized.push_back(static_cast<char>(0x91));
                }
            }

            if (valid) {
                current += normalized;
                i += 2;
                continue;
            }
        }

        finish_word();
        ++i;
    }
    finish_word();
    return result;
}

// ------------------------------------------------------------
// Получение уникальных идентификаторов слов
// create_new = true добавляет неизвестные слова в словарь
// ------------------------------------------------------------
vector<int> make_words(const string& text, HashTable& dict, int& next_id, bool create_new) {
    vector<string> tokens = tokenize(text);
    vector<int> result;

    for (const string& word : tokens) {
        int id = dict.find(word);
        if (id == -1) {
            if (!create_new) continue;
            id = next_id++;
            dict.insert(word, id);
        }
        result.push_back(id);
    }

    sort(result.begin(), result.end());
    result.erase(unique(result.begin(), result.end()), result.end());
    return result;
}

// ------------------------------------------------------------
// Базовое расстояние: симметрическая разность
// ------------------------------------------------------------
long long distance_symdiff(const vector<int>& a, const vector<int>& b) {
    size_t i = 0, j = 0;
    long long distance = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] == b[j]) { ++i; ++j; }
        else if (a[i] < b[j]) { ++distance; ++i; }
        else { ++distance; ++j; }
    }
    distance += static_cast<long long>(a.size() - i);
    distance += static_cast<long long>(b.size() - j);
    return distance;
}

// ------------------------------------------------------------
// ПОВЫШЕННЫЙ УРОВЕНЬ: расстояние Жаккара
// d = 1 - |A∩B| / |A∪B|, умножаем на 1000 для целочисленности
// ------------------------------------------------------------
long long distance_jaccard(const vector<int>& a, const vector<int>& b) {
    size_t i = 0, j = 0;
    long long inter = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] == b[j]) { ++inter; ++i; ++j; }
        else if (a[i] < b[j]) ++i;
        else ++j;
    }
    long long uni = static_cast<long long>(a.size()) + static_cast<long long>(b.size()) - inter;
    if (uni == 0) return 0;
    // 1 - inter/uni = (uni - inter)/uni
    return ((uni - inter) * 1000) / uni;
}

// ------------------------------------------------------------
// ПОВЫШЕННЫЙ УРОВЕНЬ: косинусное расстояние
// cos = |A∩B| / sqrt(|A|*|B|), d = 1 - cos
// ------------------------------------------------------------
long long distance_cosine(const vector<int>& a, const vector<int>& b) {
    size_t i = 0, j = 0;
    long long inter = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] == b[j]) { ++inter; ++i; ++j; }
        else if (a[i] < b[j]) ++i;
        else ++j;
    }
    double denom = sqrt((double)a.size() * (double)b.size());
    if (denom == 0) return 0;
    double cos_sim = inter / denom;
    double dist = 1.0 - cos_sim;
    return (long long)(dist * 1000);
}

// ------------------------------------------------------------
// Сравнение кандидатов по расстоянию, затем по номеру строки
// ------------------------------------------------------------
bool candidate_less(const Candidate& a, const Candidate& b) {
    if (a.dist != b.dist) return a.dist < b.dist;
    return a.line < b.line;
}

// ------------------------------------------------------------
// Quickselect с рандомизированным опорным элементом
// ------------------------------------------------------------
void quickselect(vector<Candidate>& a, size_t k, mt19937_64& rng) {
    if (k == 0) return;
    if (k >= a.size()) {
        sort(a.begin(), a.end(), candidate_less);
        return;
    }

    size_t left = 0;
    size_t right = a.size() - 1;
    const size_t target = k - 1;

    while (left < right) {
        uniform_int_distribution<size_t> distribution(left, right);
        size_t pivot_index = distribution(rng);
        Candidate pivot = a[pivot_index];

        size_t lt = left;
        size_t i = left;
        size_t gt = right + 1;

        while (i < gt) {
            if (candidate_less(a[i], pivot)) {
                swap(a[lt], a[i]);
                ++lt; ++i;
            }
            else if (candidate_less(pivot, a[i])) {
                --gt;
                swap(a[i], a[gt]);
            }
            else ++i;
        }

        if (target < lt) right = lt - 1;
        else if (target >= gt) left = gt;
        else break;
    }

    a.resize(k);
    sort(a.begin(), a.end(), candidate_less);
}

// ------------------------------------------------------------
// Выбор k ближайших соседей
// ------------------------------------------------------------
vector<Candidate> select_neighbors(const vector<Candidate>& candidates, size_t k, const string& method) {
    vector<Candidate> result;
    if (candidates.empty() || k == 0) return result;
    k = min(k, candidates.size());

    if (method == "sort") {
        result = candidates;
        sort(result.begin(), result.end(), candidate_less);
        result.resize(k);
    }
    else if (method == "heap") {
        MaxHeap heap(k);
        for (const Candidate& candidate : candidates) heap.push(candidate);
        result = heap.extract_sorted();
    }
    else if (method == "select") {
        result = candidates;
        static mt19937_64 rng(random_device{}());
        quickselect(result, k, rng);
    }
    return result;
}

// ------------------------------------------------------------
// Проверка метки
// ------------------------------------------------------------
bool valid_label(const string& label) {
    if (label.empty()) return false;
    for (unsigned char c : label) if (c == ' ' || c == '\t') return false;
    return true;
}

// ------------------------------------------------------------
// Разбор заголовка K <k>
// ------------------------------------------------------------
bool parse_k_header(const string& line, unsigned long long& k) {
    string s = trim(line);
    if (s.size() < 3 || s[0] != 'K') return false;
    if (s[1] != ' ' && s[1] != '\t') return false;
    string value = trim(s.substr(1));
    if (value.empty()) return false;
    for (unsigned char c : value) if (c < '0' || c > '9') return false;
    try {
        size_t pos = 0;
        k = stoull(value, &pos);
        if (pos != value.size()) return false;
    } catch (...) { return false; }
    return k >= 1 && k <= 1000000000ULL;
}

// ------------------------------------------------------------
// Основная программа
// ------------------------------------------------------------
int main(int argc, char* argv[]) {
    if (argc < 5) return 1;
    string method, input_name, output_name;
    string metric = "symdiff"; // по умолчанию базовое расстояние
    if (string(argv[1]) != "--method") return 1;
    method = argv[2];
    input_name = argv[3];
    output_name = argv[4];
    if (method != "sort" && method != "heap" && method != "select") return 1;

    // ПОВЫШЕННЫЙ УРОВЕНЬ: выбор метрики (--metric jaccard|cosine)
    if (argc >= 7 && string(argv[5]) == "--metric") {
        metric = argv[6];
    }

    ifstream input(input_name);
    if (!input.is_open()) return 1;
    ofstream output(output_name);
    if (!output.is_open()) return 1;

    bool bench_mode = (std::getenv("R3_BENCH") != nullptr);

    vector<InputLine> lines;
    string line;
    int physical_line = 0;
    while (getline(input, line)) {
        ++physical_line;
        lines.push_back({physical_line, trim(line)});
    }

    size_t pos = 0;
    while (pos < lines.size() && lines[pos].text.empty()) ++pos;
    if (pos == lines.size()) {
        output << "ERROR 1 bad_header\n";
        return 0;
    }

    unsigned long long k_value = 0;
    if (!parse_k_header(lines[pos].text, k_value)) {
        output << "ERROR " << lines[pos].number << " bad_header\n";
        return 0;
    }
    ++pos;

    while (pos < lines.size() && lines[pos].text.empty()) ++pos;
    if (pos == lines.size()) {
        output << "ERROR " << physical_line + 1 << " bad_header\n";
        return 0;
    }
    if (lines[pos].text != "TRAIN") {
        output << "ERROR " << lines[pos].number << " bad_header\n";
        return 0;
    }
    ++pos;

    HashTable dict(djb2, 16, 0.7);
    int next_id = 0;
    vector<TrainItem> train;
    vector<string> errors;
    vector<QueryItem> queries;
    map<int, string> labels_by_line;
    bool in_query = false;

    for (; pos < lines.size(); ++pos) {
        const string& current = lines[pos].text;
        int current_line = lines[pos].number;
        if (current.empty()) continue;

        if (!in_query) {
            if (current == "QUERY") { in_query = true; continue; }
            size_t separator = current.find("||");
            if (separator == string::npos) {
                errors.push_back("ERROR " + to_string(current_line) + " bad_train_line");
                continue;
            }
            string label = trim(current.substr(0, separator));
            string text = current.substr(separator + 2);
            if (!valid_label(label)) {
                errors.push_back("ERROR " + to_string(current_line) + " bad_train_line");
                continue;
            }
            vector<int> words = make_words(text, dict, next_id, true);
            train.push_back({label, current_line, words});
            labels_by_line[current_line] = label;
        }
        else {
            vector<int> words = make_words(current, dict, next_id, true);
            queries.push_back({current, words});
        }
    }

    for (const string& error : errors) output << error << '\n';

    for (size_t q = 0; q < queries.size(); ++q) {
        const vector<int>& query_words = queries[q].words;
        if (train.empty()) {
            output << "Q " << q + 1 << " -\n";
            continue;
        }

        vector<Candidate> candidates;
        candidates.reserve(train.size());
        for (const TrainItem& item : train) {
            long long dist;
            if (metric == "jaccard") dist = distance_jaccard(item.words, query_words);
            else if (metric == "cosine") dist = distance_cosine(item.words, query_words);
            else dist = distance_symdiff(item.words, query_words);
            candidates.push_back({dist, item.line});
        }

        size_t needed = static_cast<size_t>(
            min<unsigned long long>(k_value, static_cast<unsigned long long>(candidates.size()))
        );

        auto start = chrono::high_resolution_clock::now();
        vector<Candidate> neighbors = select_neighbors(candidates, needed, method);
        auto end = chrono::high_resolution_clock::now();

        if (bench_mode) {
            auto us = chrono::duration_cast<chrono::microseconds>(end - start).count();
            cerr << "BENCH method=" << method << " metric=" << metric
                 << " k=" << needed << " time_us=" << us << "\n";
        }

        if (neighbors.empty()) {
            output << "Q " << q + 1 << " -\n";
            continue;
        }

        map<string, int> votes;
        string winner;
        int best_votes = 0;
        for (const Candidate& neighbor : neighbors) {
            auto it = labels_by_line.find(neighbor.line);
            if (it == labels_by_line.end()) continue;
            const string& label = it->second;
            int current_votes = ++votes[label];
            if (current_votes > best_votes) {
                best_votes = current_votes;
                winner = label;
            }
        }

        output << "Q " << q + 1 << " " << winner;
        for (const Candidate& neighbor : neighbors) {
            output << " " << neighbor.line << ":" << neighbor.dist;
        }
        output << '\n';
    }

    return 0;
}
