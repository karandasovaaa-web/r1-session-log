#pragma once
#include <iostream>
#include <vector>
#include <string>
#include <cstdint>
#include <functional>
#include <algorithm>
#include <memory>
#include <limits>
#include <utility>

// 1. Общий интерфейс
class IDictionary {
public:
    virtual ~IDictionary() = default;
    virtual bool insert(const std::string& key, std::int64_t value) = 0;
    virtual bool find(const std::string& key, std::int64_t& out_value) const = 0;
    virtual bool erase(const std::string& key) = 0;
    virtual std::size_t size() const = 0;
    virtual void items(std::vector<std::pair<std::string, std::int64_t>>& out) const = 0;
};

// 2. Хеш-функции
struct FixedPolynomialHash {
    std::uint64_t operator()(const std::string& str) const {
        std::uint64_t hash = 0;
        for (unsigned char c : str) {
            hash = (hash * 31 + c) % (1ULL << 32);
        }
        return hash;
    }
};

struct RandomizedPolynomialHash {
    static constexpr std::uint64_t MOD = (1ULL << 61) - 1;
    std::uint64_t base;

    RandomizedPolynomialHash(std::uint64_t b) : base(b) {}

    std::uint64_t operator()(const std::string& str) const {
        std::uint64_t hash = 0;
        for (unsigned char c : str) {
            hash = (hash * base + c) % MOD;
        }
        return hash;
    }
};

struct SeededInitialPolynomialHash {
    std::uint32_t seed;
    SeededInitialPolynomialHash(std::uint32_t s) : seed(s) {}

    std::uint64_t operator()(const std::string& str) const {
        std::uint64_t hash = seed;
        for (unsigned char c : str) {
            hash = (hash * 31 + c) % (1ULL << 32);
        }
        return hash;
    }
};

// ==========================================
// ОБЫЧНОЕ ДВОИЧНОЕ ДЕРЕВО ПОИСКА (BST)
// ==========================================
class BinarySearchTree : public IDictionary {
private:
    struct Node {
        std::string key;
        std::int64_t value;
        Node* left;
        Node* right;
        Node(const std::string& k, std::int64_t v) : key(k), value(v), left(nullptr), right(nullptr) {}
    };
    Node* root = nullptr;
    std::size_t count = 0;

    void clear(Node* node) {
        if (!node) return;
        clear(node->left);
        clear(node->right);
        delete node;
    }

    void inorder(Node* node, std::vector<std::pair<std::string, std::int64_t>>& out) const {
        if (!node) return;
        inorder(node->left, out);
        out.push_back({node->key, node->value});
        inorder(node->right, out);
    }

public:
    ~BinarySearchTree() { clear(root); }

    bool insert(const std::string& key, std::int64_t value) override {
        if (!root) {
            root = new Node(key, value);
            count++;
            return true;
        }
        Node* cur = root;
        while (true) {
            if (key == cur->key) {
                cur->value = value;
                return false;
            }
            if (key < cur->key) {
                if (!cur->left) {
                    cur->left = new Node(key, value);
                    count++;
                    return true;
                }
                cur = cur->left;
            } else {
                if (!cur->right) {
                    cur->right = new Node(key, value);
                    count++;
                    return true;
                }
                cur = cur->right;
            }
        }
    }

    bool find(const std::string& key, std::int64_t& out_value) const override {
        Node* cur = root;
        while (cur) {
            if (key == cur->key) {
                out_value = cur->value;
                return true;
            }
            cur = (key < cur->key) ? cur->left : cur->right;
        }
        return false;
    }

    bool erase(const std::string& key) override {
        Node* parent = nullptr;
        Node* cur = root;
        while (cur && cur->key != key) {
            parent = cur;
            cur = (key < cur->key) ? cur->left : cur->right;
        }
        if (!cur) return false;

        if (!cur->left || !cur->right) {
            Node* child = cur->left ? cur->left : cur->right;
            if (!parent) root = child;
            else if (parent->left == cur) parent->left = child;
            else parent->right = child;
            delete cur;
        } else {
            Node* succ_parent = cur;
            Node* succ = cur->right;
            while (succ->left) {
                succ_parent = succ;
                succ = succ->left;
            }
            cur->key = succ->key;
            cur->value = succ->value;
            if (succ_parent->left == succ) succ_parent->left = succ->right;
            else succ_parent->right = succ->right;
            delete succ;
        }
        count--;
        return true;
    }

    std::size_t size() const override { return count; }

    void items(std::vector<std::pair<std::string, std::int64_t>>& out) const override {
        inorder(root, out);
    }
};

// ==========================================
// КРАСНО-ЧЕРНОЕ ДЕРЕВО (Red-Black Tree)
// ==========================================
class RedBlackTree : public IDictionary {
private:
    enum Color { RED, BLACK };
    struct Node {
        std::string key;
        std::int64_t value;
        Color color;
        Node* left;
        Node* right;
        Node* parent;
        Node(const std::string& k, std::int64_t v, Color c = RED)
            : key(k), value(v), color(c), left(nullptr), right(nullptr), parent(nullptr) {}
    };
    Node* root = nullptr;
    std::size_t count = 0;

    void rotateLeft(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        if (y->left) y->left->parent = x;
        y->parent = x->parent;
        if (!x->parent) root = y;
        else if (x == x->parent->left) x->parent->left = y;
        else x->parent->right = y;
        y->left = x;
        x->parent = y;
    }

    void rotateRight(Node* x) {
        Node* y = x->left;
        x->left = y->right;
        if (y->right) y->right->parent = x;
        y->parent = x->parent;
        if (!x->parent) root = y;
        else if (x == x->parent->right) x->parent->right = y;
        else x->parent->left = y;
        y->right = x;
        x->parent = y;
    }

    void fixInsert(Node* z) {
        while (z->parent && z->parent->color == RED) {
            if (z->parent == z->parent->parent->left) {
                Node* y = z->parent->parent->right;
                if (y && y->color == RED) {
                    z->parent->color = BLACK;
                    y->color = BLACK;
                    z->parent->parent->color = RED;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->right) {
                        z = z->parent;
                        rotateLeft(z);
                    }
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;
                    rotateRight(z->parent->parent);
                }
            } else {
                Node* y = z->parent->parent->left;
                if (y && y->color == RED) {
                    z->parent->color = BLACK;
                    y->color = BLACK;
                    z->parent->parent->color = RED;
                    z = z->parent->parent;
                } else {
                    if (z == z->parent->left) {
                        z = z->parent;
                        rotateRight(z);
                    }
                    z->parent->color = BLACK;
                    z->parent->parent->color = RED;
                    rotateLeft(z->parent->parent);
                }
            }
        }
        root->color = BLACK;
    }

    void fixDelete(Node* x) {
        while (x != root && x && x->color == BLACK) {
            if (x == x->parent->left) {
                Node* w = x->parent->right;
                if (w && w->color == RED) {
                    w->color = BLACK;
                    x->parent->color = RED;
                    rotateLeft(x->parent);
                    w = x->parent->right;
                }
                if ((!w->left || w->left->color == BLACK) && (!w->right || w->right->color == BLACK)) {
                    if (w) w->color = RED;
                    x = x->parent;
                } else {
                    if (!w->right || w->right->color == BLACK) {
                        if (w->left) w->left->color = BLACK;
                        if (w) w->color = RED;
                        rotateRight(w);
                        w = x->parent->right;
                    }
                    if (w) w->color = x->parent->color;
                    x->parent->color = BLACK;
                    if (w->right) w->right->color = BLACK;
                    rotateLeft(x->parent);
                    x = root;
                }
            } else {
                Node* w = x->parent->left;
                if (w && w->color == RED) {
                    w->color = BLACK;
                    x->parent->color = RED;
                    rotateRight(x->parent);
                    w = x->parent->left;
                }
                if ((!w->right || w->right->color == BLACK) && (!w->left || w->left->color == BLACK)) {
                    if (w) w->color = RED;
                    x = x->parent;
                } else {
                    if (!w->left || w->left->color == BLACK) {
                        if (w->right) w->right->color = BLACK;
                        if (w) w->color = RED;
                        rotateLeft(w);
                        w = x->parent->left;
                    }
                    if (w) w->color = x->parent->color;
                    x->parent->color = BLACK;
                    if (w->left) w->left->color = BLACK;
                    rotateRight(x->parent);
                    x = root;
                }
            }
        }
        if (x) x->color = BLACK;
    }

    void transplant(Node* u, Node* v) {
        if (!u->parent) root = v;
        else if (u == u->parent->left) u->parent->left = v;
        else u->parent->right = v;
        if (v) v->parent = u->parent;
    }

    Node* minimum(Node* node) {
        while (node->left) node = node->left;
        return node;
    }

    void clear(Node* node) {
        if (!node) return;
        clear(node->left);
        clear(node->right);
        delete node;
    }

    void inorder(Node* node, std::vector<std::pair<std::string, std::int64_t>>& out) const {
        if (!node) return;
        inorder(node->left, out);
        out.push_back({node->key, node->value});
        inorder(node->right, out);
    }

public:
    ~RedBlackTree() { clear(root); }

    bool insert(const std::string& key, std::int64_t value) override {
        Node* z = new Node(key, value);
        Node* y = nullptr;
        Node* x = root;

        while (x) {
            y = x;
            if (z->key == x->key) {
                x->value = value;
                delete z;
                return false;
            }
            x = (z->key < x->key) ? x->left : x->right;
        }

        z->parent = y;
        if (!y) root = z;
        else if (z->key < y->key) y->left = z;
        else y->right = z;

        count++;
        fixInsert(z);
        return true;
    }

    bool find(const std::string& key, std::int64_t& out_value) const override {
        Node* cur = root;
        while (cur) {
            if (key == cur->key) {
                out_value = cur->value;
                return true;
            }
            cur = (key < cur->key) ? cur->left : cur->right;
        }
        return false;
    }

    bool erase(const std::string& key) override {
        Node* z = root;
        while (z && z->key != key) {
            z = (key < z->key) ? z->left : z->right;
        }
        if (!z) return false;

        Node* y = z;
        Node* x = nullptr;
        Node* x_parent = nullptr;
        Color y_original_color = y->color;

        if (!z->left) {
            x = z->right;
            x_parent = z->parent;
            transplant(z, z->right);
        } else if (!z->right) {
            x = z->left;
            x_parent = z->parent;
            transplant(z, z->left);
        } else {
            y = minimum(z->right);
            y_original_color = y->color;
            x = y->right;
            if (y->parent == z) {
                x_parent = y;
                if (x) x->parent = y;
            } else {
                x_parent = y->parent;
                transplant(y, y->right);
                y->right = z->right;
                y->right->parent = y;
            }
            transplant(z, y);
            y->left = z->left;
            y->left->parent = y;
            y->color = z->color;
        }
        delete z;
        count--;

        if (y_original_color == BLACK) {
            if (x) {
                fixDelete(x);
            } else if (x_parent) {
                Node temp("", 0, BLACK);
                temp.parent = x_parent;
                if (x_parent->left == nullptr) x_parent->left = &temp;
                else x_parent->right = &temp;
                fixDelete(&temp);
                if (temp.parent->left == &temp) temp.parent->left = nullptr;
                else temp.parent->right = nullptr;
            }
        }
        return true;
    }

    std::size_t size() const override { return count; }

    void items(std::vector<std::pair<std::string, std::int64_t>>& out) const override {
        inorder(root, out);
    }
};