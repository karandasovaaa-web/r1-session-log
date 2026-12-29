// Р5. Карандасов А.А., вариант 03
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <queue>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

using namespace std;
using Clock = chrono::steady_clock;

struct Result {
    unsigned long long count = 0;
    long long first = -1;

    void add(size_t pos) {
        if (count == 0) first = static_cast<long long>(pos);
        ++count;
    }
};

// Строки ссылаются на буфер файла. Сам буфер живёт до конца main.
struct InputData {
    vector<string_view> signatures;
    string_view data;
};

string_view trimHeader(string_view s) {
    while (!s.empty() && (s.front() == ' ' || s.front() == '\t'))
        s.remove_prefix(1);
    while (!s.empty() && (s.back() == ' ' || s.back() == '\t'))
        s.remove_suffix(1);
    return s;
}

// Возвращает номер первой ошибочной строки или 0 при успехе.
size_t parseInput(string_view raw, InputData& input) {
    size_t pos = 0, number = 0;
    bool header = false;
    while (pos < raw.size()) {
        ++number;
        size_t begin = pos;
        while (pos < raw.size() && raw[pos] != '\n') ++pos;
        string_view line = raw.substr(begin, pos - begin);
        if (pos < raw.size()) ++pos;
        if (!line.empty() && line.back() == '\r') line.remove_suffix(1);

        if (!header) {
            line = trimHeader(line);
            if (line.empty()) continue;
            if (line != "SIGNATURES") return number;
            header = true;
        } else if (line == "DATA") {
            input.data = raw.substr(pos);  // после маркера оставляем все байты
            return 0;
        } else if (!line.empty()) {
            input.signatures.push_back(line);
        }
    }
    return number + 1;
}

// Наивный поиск. В худшем случае на каждой позиции сравниваем все байты образца.
vector<Result> searchNaive(const InputData& input) {
    vector<Result> result(input.signatures.size());
    const auto text = input.data;
    for (size_t id = 0; id < result.size(); ++id) {
        const auto pattern = input.signatures[id];
        size_t m = pattern.size();
        if (m > text.size()) continue;
        // Сдвиг ровно на один байт сохраняет перекрывающиеся вхождения.
        for (size_t i = 0; i <= text.size() - m; ++i) {
            size_t j = 0;
            while (j < m && text[i + j] == pattern[j]) ++j;
            if (j == m) result[id].add(i);
        }
    }
    return result;
}

// Повышенный уровень. Для КМП pi[i] хранит длину самого длинного собственного префикса
// строки pattern[0..i], который также является её суффиксом.
vector<size_t> prefixFunction(string_view pattern) {
    vector<size_t> pi(pattern.size(), 0);
    for (size_t i = 1; i < pattern.size(); ++i) {
        size_t j = pi[i - 1];
        while (j > 0 && pattern[i] != pattern[j]) j = pi[j - 1];
        if (pattern[i] == pattern[j]) ++j;
        pi[i] = j;
    }
    return pi;
}

// Повышенный уровень. КМП для одной сигнатуры.
Result kmp(string_view pattern, string_view text) {
    Result result;
    if (pattern.size() > text.size()) return result;
    vector<size_t> pi = prefixFunction(pattern);
    // j — длина уже совпавшего префикса. При несовпадении укорачиваем его, не возвращаясь назад по тексту.
    size_t j = 0;
    for (size_t i = 0; i < text.size(); ++i) {
        while (j > 0 && text[i] != pattern[j]) j = pi[j - 1];
        if (text[i] == pattern[j]) ++j;
        if (j == pattern.size()) {
            result.add(i + 1 - j);
            j = pi[j - 1];  // конец вхождения может быть началом следующего
        }
    }
    return result;
}

// Один запуск КМП занимает O(n + m). Для каждой новой сигнатуры текст читается заново.
vector<Result> searchKMP(const InputData& input) {
    vector<Result> result;
    result.reserve(input.signatures.size());
    for (auto s : input.signatures) result.push_back(kmp(s, input.data));
    return result;
}

// Ахо-Корасик. Одинаковые начала сигнатур используют общую ветвь бора.
struct Node {
    unordered_map<unsigned char, int> next;
    vector<size_t> output;  // одинаковым сигнатурам принадлежат разные номера
    // link ведёт к самому длинному собственному суффиксу, который есть в боре.
    int link = 0;
    // outputLink ведёт к ближайшему суффиксу, на котором заканчивается сигнатура.
    int outputLink = -1;
};

// Ищем переход из текущей вершины, затем из её суффиксов.
int step(const vector<Node>& trie, int v, unsigned char c) {
    while (true) {
        auto it = trie[v].next.find(c);
        if (it != trie[v].next.end()) return it->second;
        if (v == 0) return 0;
        v = trie[v].link;
    }
}

vector<Node> buildAutomaton(const InputData& input) {
    vector<Node> trie(1);
    for (size_t id = 0; id < input.signatures.size(); ++id) {
        int v = 0;
        auto pattern = input.signatures[id];
        if (pattern.size() > input.data.size()) continue;
        for (unsigned char c : pattern) {
            auto it = trie[v].next.find(c);
            if (it == trie[v].next.end()) {
                int u = static_cast<int>(trie.size());
                trie[v].next.emplace(c, u);
                trie.emplace_back();
                v = u;
            } else {
                v = it->second;
            }
        }
        trie[v].output.push_back(id);
    }

    // У детей корня ссылка уже равна нулю. Дальше идём по уровням.
    queue<int> q;
    for (auto edge : trie[0].next) q.push(edge.second);
    while (!q.empty()) {
        int v = q.front();
        q.pop();
        for (auto [c, u] : trie[v].next) {
            // Идём по уровням, поэтому ссылки для более коротких префиксов уже известны.
            int suffix = step(trie, trie[v].link, c);
            trie[u].link = suffix;
            trie[u].outputLink = trie[suffix].output.empty()
                               ? trie[suffix].outputLink : suffix;
            q.push(u);
        }
    }
    return trie;
}

// Один проход по данным. В среднем O(n + Z + K), где Z — число вхождений, K — число сигнатур.
vector<Result> searchAC(const InputData& input, const vector<Node>& trie) {
    vector<Result> result(input.signatures.size());
    int state = 0;
    for (size_t i = 0; i < input.data.size(); ++i) {
        state = step(trie, state, static_cast<unsigned char>(input.data[i]));
        // Например, после she выходная ссылка даёт ещё и he.
        for (int v = state; v != -1; v = trie[v].outputLink) {
            // i — индекс последнего байта совпадения. Для длины m начало равно i + 1 − m.
            for (size_t id : trie[v].output)
                result[id].add(i + 1 - input.signatures[id].size());
        }
    }
    return result;
}

// Замеры. Время чтения, разбора, построения и поиска разделено.
double milliseconds(Clock::time_point a, Clock::time_point b) {
    return chrono::duration<double, milli>(b - a).count();
}

// При коротких операциях накапливаем не менее 15 мс на пробу.
// Время потребления результата и освобождения памяти между вызовами исключено.
template<class Operation, class Consume>
void series(const char* name, Operation run, Consume consume) {
    unsigned long long checksum = 0;
    // Первые три пробы идут на прогрев. По следующим семи считаем медиану и разброс.
    for (int sample = -3; sample < 7; ++sample) {
        double total = 0;
        int runs = 0;
        do {
            auto start = Clock::now();
            auto value = run();
            total += milliseconds(start, Clock::now());
            checksum += consume(value);
            ++runs;
        } while (total < 15.0);
        if (sample >= 0)
            cerr << name << ' ' << sample + 1 << ' ' << runs << ' '
                 << total << ' ' << total / runs << ' ' << checksum << '\n';
    }
}

int main(int argc, char** argv) {
    string method;
    vector<string> files;
    bool measure = false, repeat = false;
    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--method" && i + 1 < argc) method = argv[++i];
        else if (arg.compare(0, 9, "--method=") == 0) method = arg.substr(9);
        else if (arg == "--bench") measure = true;
        else if (arg == "--series") repeat = true;
        else files.push_back(arg);
    }
    if (files.size() != 2 || files[0] == files[1] ||
        (method != "naive" && method != "ac" && method != "kmp")) {
        cerr << "Usage: solution --method naive|ac|kmp input output [--bench] [--series]\n";
        return 1;
    }

    auto start = Clock::now();
    ifstream in(files[0], ios::binary);
    if (!in) return 1;
    string raw((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
    if (in.bad()) return 1;
    in.close();
    auto readEnd = Clock::now();
    InputData input;
    size_t error = parseInput(raw, input);
    auto parseEnd = Clock::now();
    ofstream out(files[1], ios::binary);
    if (!out) return 1;
    if (error) {
        out << "ERROR " << error << " bad_header\n";
        out.close();
        return out ? 0 : 1;
    }

    vector<Node> trie;
    auto buildStart = Clock::now();
    if (method == "ac") trie = buildAutomaton(input);
    auto buildEnd = Clock::now();

    auto search = [&]() {
        if (method == "naive") return searchNaive(input);
        if (method == "kmp") return searchKMP(input);
        return searchAC(input, trie);
    };
    auto searchStart = Clock::now();
    auto answers = search();
    auto searchEnd = Clock::now();
    for (const Result& r : answers) out << r.count << ' ' << r.first << '\n';
    out.close();
    if (!out) return 1;

    const char* env = getenv("R5_BENCH");
    cerr << fixed << setprecision(7);
    if (measure || repeat || (env && string(env) == "1")) {
        cerr << "R5_BENCH method=" << method
             << " read_ms=" << milliseconds(start, readEnd)
             << " parse_ms=" << milliseconds(readEnd, parseEnd)
             << " build_ms=" << (method == "ac" ? milliseconds(buildStart, buildEnd) : 0)
             << " search_ms=" << milliseconds(searchStart, searchEnd)
             << " nodes=" << trie.size() << " capacity=" << trie.capacity()
             << " node_bytes=" << sizeof(Node) << '\n';
    }
    if (repeat) {
        if (method == "ac") {
            series("build", [&]() { return buildAutomaton(input); },
                [](const vector<Node>& t) {
                    unsigned long long sum = t.size();
                    for (auto& v : t) sum += v.link + v.output.size();
                    return sum;
                });
        }
        series("search", search, [](const vector<Result>& results) {
            unsigned long long sum = 0;
            for (auto r : results) sum += r.count + (r.first + 1);
            return sum;
        });
    }
    return 0;
}
