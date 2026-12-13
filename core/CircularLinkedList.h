// CircularLinkedList.h - used by the Duty Roster.
// Singly circular: the last node points back to the first.
// We keep only `last` (so last->next is the head) plus `cur`, the operator on duty.
// Traversal stops when it gets back to where it started, never at nullptr.
#pragma once

template <typename T>
class CircularLinkedList {
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& d) : data(d), next(nullptr) {}
    };

    Node* last = nullptr;
    Node* cur = nullptr;     // operator on duty
    int count = 0;

public:
    CircularLinkedList() = default;
    ~CircularLinkedList() { clear(); }
    CircularLinkedList(const CircularLinkedList&) = delete;
    CircularLinkedList& operator=(const CircularLinkedList&) = delete;

    int size() const { return count; }
    bool empty() const { return last == nullptr; }

    // O(1): insert after last, then the new node becomes last.
    // The first operator ever added goes on duty.
    T* add(const T& value) {
        Node* n = new Node(value);
        if (!last) {
            n->next = n;                     // one node points to itself
            last = n;
            cur = n;
        } else {
            n->next = last->next;            // new node -> head
            last->next = n;
            last = n;
        }
        ++count;
        return &n->data;
    }

    // Removes the first node matching pred. Handles: the only node, the head,
    // the last node, and the operator on duty (duty passes to the next one).
    template <typename Pred>
    bool removeIf(Pred pred, T* removedOut = nullptr) {
        if (!last) return false;
        Node* prev = last;
        Node* p = last->next;                // start at head
        for (int i = 0; i < count; ++i) {
            if (pred(p->data)) {
                if (removedOut) *removedOut = p->data;
                if (p == p->next) {          // the only node
                    delete p;
                    last = cur = nullptr;
                    count = 0;
                    return true;
                }
                prev->next = p->next;        // unlink (covers the head too)
                if (p == last) last = prev;  // deleting the last node
                if (p == cur) cur = p->next; // duty moves to the next operator
                delete p;
                --count;
                return true;
            }
            prev = p;
            p = p->next;
        }
        return false;
    }

    // Rotate duty: cur moves one step around the circle (last wraps to head).
    bool rotate() {
        if (!cur) return false;
        cur = cur->next;
        return true;
    }

    T* current() { return cur ? &cur->data : nullptr; }
    const T* current() const { return cur ? &cur->data : nullptr; }

    template <typename Pred>
    T* findIf(Pred pred) const {
        if (!last) return nullptr;
        Node* p = last->next;
        do {
            if (pred(p->data)) return &p->data;
            p = p->next;
        } while (p != last->next);
        return nullptr;
    }

    // From the head, once around.
    template <typename Fn>
    void forEach(Fn fn) const {
        if (!last) return;
        Node* p = last->next;
        do {
            fn(p->data);
            p = p->next;
        } while (p != last->next);           // back at the start: stop
    }

    // From the operator on duty, once around (the rotation order).
    template <typename Fn>
    void forEachFromCurrent(Fn fn) const {
        if (!cur) return;
        Node* p = cur;
        do {
            fn(p->data);
            p = p->next;
        } while (p != cur);
    }

    template <typename Pred>
    int countIf(Pred pred) const {
        int c = 0;
        forEach([&](const T& v) { if (pred(v)) ++c; });
        return c;
    }

    // Break the circle first, then delete like a normal singly list.
    void clear() {
        if (!last) return;
        Node* p = last->next;
        last->next = nullptr;
        while (p) {
            Node* nx = p->next;
            delete p;
            p = nx;
        }
        last = cur = nullptr;
        count = 0;
    }
};
