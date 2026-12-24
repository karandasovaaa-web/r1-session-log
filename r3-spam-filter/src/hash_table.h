#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <cstdint>
#include <functional>
#include <algorithm>
#include <memory>

// Твоя хеш-функция djb2 (вариант 3)
inline uint64_t djb2(const std::string& str) {
    uint64_t hash = 5381;
    for (unsigned char c : str) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }
    return hash;
}

class HashTable {
private:
    struct Entry {
        std::string key;
        int value;
        bool occupied = false;
        bool deleted = false; // Надгробие: помечает удаленный элемент
    };

    std::vector<Entry> table;
    size_t capacity;
    size_t size_;
    size_t tombstones;
    double load_factor_threshold;
    std::function<uint64_t(const std::string&)> hash_func;

    // Рехеширование: создаём таблицу в 2 раза больше и перекладываем элементы
    void rehash() {
        std::vector<Entry> old_table = std::move(table);
        capacity *= 2;
        size_ = 0;
        tombstones = 0;
        table.assign(capacity, Entry());

        for (const auto& entry : old_table) {
            if (entry.occupied && !entry.deleted) {
                insert(entry.key, entry.value);
            }
        }
    }

public:
    HashTable(std::function<uint64_t(const std::string&)> hf,
              size_t initial_capacity = 16, double threshold = 0.7)
        : capacity(initial_capacity), size_(0), tombstones(0),
          load_factor_threshold(threshold), hash_func(hf) {
        table.assign(capacity, Entry());
    }

    // Вставка с линейным пробированием.
    // Возвращает true, если ключ новый, false — если обновили.
    bool insert(const std::string& key, int value) {
        if ((double)(size_ + tombstones + 1) / capacity > load_factor_threshold) {
            rehash();
        }

        size_t index = hash_func(key) % capacity;
        size_t start_index = index;
        size_t first_deleted = capacity;

        // Идём по цепочке пробирования, пока не найдём наш ключ или пустую ячейку
        while (table[index].occupied || table[index].deleted) {
            if (table[index].occupied && !table[index].deleted && table[index].key == key) {
                table[index].value = value;
                return false; // Обновили
            }
            if (table[index].deleted && first_deleted == capacity) {
                first_deleted = index;
            }
            index = (index + 1) % capacity; // <-- Линейное пробирование
            if (index == start_index) break;
        }

        if (first_deleted != capacity) {
            index = first_deleted;
            tombstones--;
        }

        table[index].key = key;
        table[index].value = value;
        table[index].occupied = true;
        table[index].deleted = false;
        size_++;
        return true; // Новый
    }

    // Поиск с линейным пробированием.
    // Возвращает -1, если не найден.
    int find(const std::string& key) const {
        size_t index = hash_func(key) % capacity;
        size_t start_index = index;

        // Поиск: та же логика, что и в insert
        while (table[index].occupied || table[index].deleted) {
            if (table[index].occupied && !table[index].deleted && table[index].key == key) {
                return table[index].value;
            }
            index = (index + 1) % capacity;
            if (index == start_index) break;
        }
        return -1;
    }

    // Количество живых элементов
    size_t size() const { return size_; }
};