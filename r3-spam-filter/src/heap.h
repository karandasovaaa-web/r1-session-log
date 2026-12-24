
#pragma once

#include <vector>
#include <algorithm>
#include <cstddef>

struct Candidate {
    long long dist;
    int line;

    bool operator<(const Candidate& other) const {
        if (dist != other.dist) {
            return dist < other.dist;
        }

        return line < other.line;
    }
};

class MaxHeap {
private:
    std::vector<Candidate> heap;
    size_t k;

    void sift_up(size_t i) {
        while (i > 0) {
            size_t parent = (i - 1) / 2;

            if (heap[parent] < heap[i]) {
                std::swap(heap[parent], heap[i]);
                i = parent;
            }
            else {
                break;
            }
        }
    }

    void sift_down(size_t i) {
        while (true) {
            size_t left = 2 * i + 1;
            size_t right = 2 * i + 2;
            size_t largest = i;

            if (left < heap.size() &&
                heap[largest] < heap[left]) {
                largest = left;
            }

            if (right < heap.size() &&
                heap[largest] < heap[right]) {
                largest = right;
            }

            if (largest == i) {
                break;
            }

            std::swap(heap[i], heap[largest]);
            i = largest;
        }
    }

public:
    explicit MaxHeap(size_t size_k) : k(size_k) {}

    void push(const Candidate& c) {
        if (k == 0) {
            return;
        }

        if (heap.size() < k) {
            heap.push_back(c);
            sift_up(heap.size() - 1);
        }
        else if (c < heap[0]) {
            heap[0] = c;
            sift_down(0);
        }
    }

    std::vector<Candidate> extract_sorted() {
        std::vector<Candidate> result = heap;

        std::sort(result.begin(), result.end());

        return result;
    }

    bool empty() const {
        return heap.empty();
    }

    size_t size() const {
        return heap.size();
    }
};
