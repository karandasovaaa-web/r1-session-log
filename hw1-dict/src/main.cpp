#include "dictionary.h"
#include "hash_table.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <random>

// Проверка, является ли символ пробельным
static bool is_space(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f';
}

// Разбиение строки на токены (команды и аргументы)
static std::vector<std::string> split_tokens(const std::string& line) {
    std::vector<std::string> t;
    std::size_t i = 0;
    while (i < line.size()) {
        while (i < line.size() && is_space(static_cast<unsigned char>(line[i]))) ++i;
        if (i == line.size()) break;
        std::size_t j = i;
        while (j < line.size() && !is_space(static_cast<unsigned char>(line[j]))) ++j;
        t.emplace_back(line.data() + i, j - i);
        i = j;
    }
    return t;
}

// Проверка корректности ключа (1-256 байт, без пробелов)
static bool valid_key(const std::string& s) {
    if (s.empty() || s.size() > 256) return false;
    for (unsigned char c : s) if (c <= 0x20 || c == 0x7f) return false;
    return true;
}

// Парсинг 64-битного целого числа с проверкой переполнения
static bool parse_i64(const std::string& s, std::int64_t& out) {
    if (s.empty()) return false;
    std::size_t i = 0;
    bool neg = false;
    if (s[0] == '-') { neg = true; i = 1; if (i == s.size()) return false; }
    const std::uint64_t limit = neg ? (1ULL << 63) : static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
    std::uint64_t value = 0;
    for (; i < s.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c < '0' || c > '9') return false;
        const unsigned digit = c - '0';
        if (value > (limit - digit) / 10) return false;
        value = value * 10 + digit;
    }
    if (neg) out = value == (1ULL << 63) ? std::numeric_limits<std::int64_t>::min() : -static_cast<std::int64_t>(value);
    else out = static_cast<std::int64_t>(value);
    return true;
}

// Создание нужной структуры по имени (hash, bst, tree)
static std::unique_ptr<IDictionary> make_dict(const std::string& name) {
    if (name == "hash") return std::make_unique<HashTable>(FixedPolynomialHash{});
    if (name == "bst") return std::make_unique<BinarySearchTree>();
    if (name == "tree") return std::make_unique<RedBlackTree>();
    return nullptr;
}

int main(int argc, char** argv) {
    if (argc != 5 || std::string(argv[1]) != "--impl") return 2;
    std::unique_ptr<IDictionary> dict;
    if (std::string(argv[2]) == "hash") {
        const char* mode = std::getenv("HW1_HASH_MODE");
        if (mode && std::string(mode) == "random-base") {
            // ПОВЫШЕННЫЙ УРОВЕНЬ: включаем рандомизацию при наличии переменной окружения
            std::random_device rd; std::mt19937_64 gen(rd());
            std::uniform_int_distribution<std::uint64_t> dist(257, RandomizedPolynomialHash::MOD - 2);
            dict = std::make_unique<HashTable>(RandomizedPolynomialHash(dist(gen)));
        } else dict = make_dict(argv[2]);
    } else dict = make_dict(argv[2]);
    if (!dict) return 2;
    std::ifstream in(argv[3], std::ios::binary); std::ofstream out(argv[4], std::ios::binary);
    if (!in || !out) return 2;
    std::string line;
    while (std::getline(in, line)) {
        auto t = split_tokens(line);
        if (t.empty()) continue;
        if (t[0] == "INSERT" && t.size() == 3 && valid_key(t[1])) {
            std::int64_t v;
            if (!parse_i64(t[2], v)) { out << "BAD\n"; continue; }
            out << (dict->insert(t[1], v) ? "NEW" : "UPDATED") << '\n';
        } else if (t[0] == "FIND" && t.size() == 2 && valid_key(t[1])) {
            std::int64_t v;
            if (dict->find(t[1], v)) out << v << '\n'; else out << "NOT_FOUND\n";
        } else if (t[0] == "ERASE" && t.size() == 2 && valid_key(t[1])) {
            out << (dict->erase(t[1]) ? "ERASED" : "ABSENT") << '\n';
        } else if (t[0] == "SIZE" && t.size() == 1) {
            out << dict->size() << '\n';
        } else if (t[0] == "DUMP" && t.size() == 1) {
            std::vector<std::pair<std::string, std::int64_t>> a; dict->items(a);
            out << "DUMP " << a.size() << '\n';
            for (const auto& p : a) { out.write(p.first.data(), static_cast<std::streamsize>(p.first.size())); out << ' ' << p.second << '\n'; }
        } else out << "BAD\n";
    }
    return (in.bad() || !out) ? 2 : 0;
}