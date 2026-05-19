#include <vector>
#include <functional>
#include <iostream>
#include <optional>

template <typename T, typename Hash = std::hash<T>, typename Equal = std::equal_to<T>>
class HashTable {
private:
    enum State { EMPTY, OCCUPIED, DELETED };

    struct Node {
        T value;
        State state = EMPTY;
    };

    std::vector<Node> table;
    size_t capacity;
    size_t size_ = 0;

    Hash hashFunc;
    Equal equalFunc;

    const double A = 0.6180339887;

    size_t h1(const T& key) const {
        return hashFunc(key);
    }

    size_t h(const T& key) const {
        double frac = (h1(key) * A) - floor(h1(key) * A);
        return static_cast<size_t>(capacity * frac);
    }

    size_t probe(const T& key, size_t i) const {
        return (h(key) + i + i * i) % capacity;
    }

public:
    HashTable(size_t cap) : capacity(cap), table(cap) {}

    bool insert(const T& key, size_t& collisions) {
        collisions = 0;
        std::optional<size_t> firstDeletedIdx;

        for (size_t i = 0; i < capacity; ++i) {
            size_t idx = probe(key, i);

            if (table[idx].state == EMPTY) {
                size_t insertIdx = firstDeletedIdx.value_or(idx);
                table[insertIdx] = { key, OCCUPIED };
                size_++;
                return true;
            }

            if (table[idx].state == OCCUPIED && equalFunc(table[idx].value, key)) {
                return false;
            }

            if (table[idx].state == DELETED && !firstDeletedIdx.has_value()) {
                firstDeletedIdx = idx;
            }

            collisions++;
        }

        if (firstDeletedIdx.has_value()) {
            size_t insertIdx = firstDeletedIdx.value();
            table[insertIdx] = { key, OCCUPIED };
            size_++;
            return true;
        }

        return false;
    }

    bool contains(const T& key, size_t& collisions) const {
        collisions = 0;

        for (size_t i = 0; i < capacity; ++i) {
            size_t idx = probe(key, i);

            if (table[idx].state == EMPTY)
                return false;

            if (table[idx].state == OCCUPIED && equalFunc(table[idx].value, key))
                return true;

            collisions++;
        }
        return false;
    }

    bool erase(const T& key) {
        for (size_t i = 0; i < capacity; ++i) {
            size_t idx = probe(key, i);

            if (table[idx].state == EMPTY)
                return false;

            if (table[idx].state == OCCUPIED && equalFunc(table[idx].value, key)) {
                table[idx].state = DELETED;
                size_--;
                return true;
            }
        }
        return false;
    }

    void print() const {
        for (size_t i = 0; i < capacity; ++i) {
            std::cout << i << ": ";
            if (table[i].state == OCCUPIED) {
                std::cout << "value=" << table[i].value
                    << ", hash=" << h(table[i].value);
            }
            else {
                std::cout << "empty";
            }
            std::cout << "\n";
        }
    }
};