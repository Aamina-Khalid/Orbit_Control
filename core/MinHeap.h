// MinHeap.h - binary min-heap (priority queue) stored in a manually grown array.
// Used by Dijkstra's algorithm to always expand the closest unvisited vertex.
// For index i: parent (i-1)/2, children 2i+1 and 2i+2.  push/pop are O(log n).
#pragma once

template <typename T>   // T needs operator<
class MinHeap {
    T* a = nullptr;
    int n = 0;
    int cap = 0;

public:
    explicit MinHeap(int capacity = 16) : a(new T[capacity]), n(0), cap(capacity) {}
    ~MinHeap() { delete[] a; }
    MinHeap(const MinHeap&) = delete;
    MinHeap& operator=(const MinHeap&) = delete;

    int size() const { return n; }
    bool empty() const { return n == 0; }

    void push(const T& value) {
        if (n == cap) grow();
        a[n] = value;
        siftUp(n);
        ++n;
    }

    bool pop(T& out) {                    // removes the smallest item
        if (n == 0) return false;
        out = a[0];
        --n;
        if (n > 0) {
            a[0] = a[n];
            siftDown(0);
        }
        return true;
    }

private:
    void grow() {
        int newCap = cap * 2;
        T* b = new T[newCap];
        for (int i = 0; i < n; ++i) b[i] = a[i];
        delete[] a;
        a = b;
        cap = newCap;
    }

    void siftUp(int i) {
        while (i > 0) {
            int p = (i - 1) / 2;
            if (!(a[i] < a[p])) break;
            T t = a[i]; a[i] = a[p]; a[p] = t;
            i = p;
        }
    }

    void siftDown(int i) {
        while (true) {
            int l = 2 * i + 1, r = l + 1, s = i;
            if (l < n && a[l] < a[s]) s = l;
            if (r < n && a[r] < a[s]) s = r;
            if (s == i) break;
            T t = a[i]; a[i] = a[s]; a[s] = t;
            i = s;
        }
    }
};
