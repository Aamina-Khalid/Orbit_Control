// HashTable.h - hash table with separate chaining, used as the Operator Name Index.
// Key -> bucket via the djb2 string hash. Each bucket is a small singly linked chain.
// Average O(1) lookup, so duplicate-name checks don't need to walk the roster circle.
// When the load factor passes 0.75 the table grows and every entry is rehashed.
#pragma once
#include <string>

template <typename V>
class HashTable {
    struct Node {
        std::string key;
        V value;
        Node* next;
        Node(const std::string& k, const V& v, Node* n) : key(k), value(v), next(n) {}
    };

    Node** buckets = nullptr;   // raw array of chain heads
    int bucketCount = 0;
    int count = 0;

public:
    explicit HashTable(int initialBuckets = 11) { allocate(initialBuckets); }
    ~HashTable() { clear(); delete[] buckets; }
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    int size() const { return count; }
    int buckets_() const { return bucketCount; }

    static unsigned long hash(const std::string& s) {      // djb2
        unsigned long h = 5381;
        for (unsigned char c : s) h = ((h << 5) + h) + c;  // h * 33 + c
        return h;
    }
    int indexOf(const std::string& key) const {
        return static_cast<int>(hash(key) % static_cast<unsigned long>(bucketCount));
    }

    bool insert(const std::string& key, const V& value) {
        if (find(key)) return false;                       // no duplicates
        if ((count + 1) * 4 > bucketCount * 3) rehash(bucketCount * 2 + 1);
        int i = indexOf(key);
        buckets[i] = new Node(key, value, buckets[i]);     // push at chain head
        ++count;
        return true;
    }

    V* find(const std::string& key) const {
        for (Node* p = buckets[indexOf(key)]; p; p = p->next)
            if (p->key == key) return &p->value;
        return nullptr;
    }

    bool remove(const std::string& key) {
        int i = indexOf(key);
        Node* prev = nullptr;
        for (Node* p = buckets[i]; p; prev = p, p = p->next) {
            if (p->key == key) {
                if (prev) prev->next = p->next;
                else buckets[i] = p->next;
                delete p;
                --count;
                return true;
            }
        }
        return false;
    }

    int usedBuckets() const {
        int u = 0;
        for (int i = 0; i < bucketCount; ++i) if (buckets[i]) ++u;
        return u;
    }

    int longestChain() const {
        int best = 0;
        for (int i = 0; i < bucketCount; ++i) {
            int len = 0;
            for (Node* p = buckets[i]; p; p = p->next) ++len;
            if (len > best) best = len;
        }
        return best;
    }

    void clear() {
        for (int i = 0; i < bucketCount; ++i) {
            Node* p = buckets[i];
            while (p) { Node* nx = p->next; delete p; p = nx; }
            buckets[i] = nullptr;
        }
        count = 0;
    }

private:
    void allocate(int n) {
        bucketCount = n;
        buckets = new Node*[n];
        for (int i = 0; i < n; ++i) buckets[i] = nullptr;
    }

    void rehash(int newSize) {
        Node** old = buckets;
        int oldCount = bucketCount;
        allocate(newSize);
        for (int i = 0; i < oldCount; ++i) {               // move nodes, no copying
            Node* p = old[i];
            while (p) {
                Node* nx = p->next;
                int j = indexOf(p->key);
                p->next = buckets[j];
                buckets[j] = p;
                p = nx;
            }
        }
        delete[] old;
    }
};
