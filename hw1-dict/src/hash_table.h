#pragma once
#include "dictionary.h"

template <typename HashFunc>
class HashTable : public IDictionary {
private:
    enum class State { EMPTY, OCCUPIED, DELETED };

    struct Entry {
        std::string key;
        std::int64_t value;
        State state = State::EMPTY;
    };

    std::vector<Entry> table;
    std::size_t capacity;
    std::size_t size_; // Используем size_, чтобы не конфликтовать с методом size()
    std::size_t tombstones;
    double load_factor_threshold;
    HashFunc hash_func;

    void rehash() {
        std::vector<Entry> old_table = std::move(table);
        capacity *= 2;
        size_ = 0;
        tombstones = 0;
        table.assign(capacity, Entry());

        for (const auto& entry : old_table) {
            if (entry.state == State::OCCUPIED) {
                insert(entry.key, entry.value);
            }
        }
    }

public:
    HashTable(HashFunc hf, std::size_t initial_capacity = 16, double threshold = 0.7)
        : capacity(initial_capacity), size_(0), tombstones(0),
          load_factor_threshold(threshold), hash_func(hf) {
        table.assign(capacity, Entry());
    }

    bool insert(const std::string& key, std::int64_t value) override {
        if ((double)(size_ + tombstones + 1) / capacity > load_factor_threshold) {
            rehash();
        }

        std::size_t index = hash_func(key) % capacity;
        std::size_t start_index = index;
        std::size_t first_deleted = capacity;

        while (table[index].state != State::EMPTY) {
            if (table[index].state == State::OCCUPIED && table[index].key == key) {
                table[index].value = value;
                return false; // UPDATED (вернули false, так как ключ уже был)
            }
            if (table[index].state == State::DELETED && first_deleted == capacity) {
                first_deleted = index;
            }
            index = (index + 1) % capacity;
            if (index == start_index) break;
        }

        if (first_deleted != capacity) {
            index = first_deleted;
            tombstones--;
        }

        table[index].key = key;
        table[index].value = value;
        table[index].state = State::OCCUPIED;
        size_++;
        return true; // NEW
    }

    bool find(const std::string& key, std::int64_t& out_value) const override {
        std::size_t index = hash_func(key) % capacity;
        std::size_t start_index = index;

        while (table[index].state != State::EMPTY) {
            if (table[index].state == State::OCCUPIED && table[index].key == key) {
                out_value = table[index].value;
                return true;
            }
            index = (index + 1) % capacity;
            if (index == start_index) break;
        }
        return false;
    }

    bool erase(const std::string& key) override {
        std::size_t index = hash_func(key) % capacity;
        std::size_t start_index = index;

        while (table[index].state != State::EMPTY) {
            if (table[index].state == State::OCCUPIED && table[index].key == key) {
                table[index].state = State::DELETED;
                table[index].key.clear();
                size_--;
                tombstones++;
                return true;
            }
            index = (index + 1) % capacity;
            if (index == start_index) break;
        }
        return false;
    }

    std::size_t size() const override { return size_; }

    void items(std::vector<std::pair<std::string, std::int64_t>>& out) const override {
        for (const auto& entry : table) {
            if (entry.state == State::OCCUPIED) {
                out.push_back({entry.key, entry.value});
            }
        }
        std::sort(out.begin(), out.end());
    }
};