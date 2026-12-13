// DoublyLinkedList.h - used by the Mission Log.
// Each node has prev and next, so the operator can move both ways,
// insert/delete in the middle in O(1) at the cursor, and read newest-first
// by walking prev pointers from the tail.
#pragma once

template <typename T>
class DoublyLinkedList {
    struct Node {
        T data;
        Node* prev;
        Node* next;
        explicit Node(const T& d) : data(d), prev(nullptr), next(nullptr) {}
    };

    Node* head = nullptr;
    Node* tail = nullptr;
    Node* cur = nullptr;    // the "current entry" cursor
    int count = 0;

public:
    DoublyLinkedList() = default;
    ~DoublyLinkedList() { clear(); }
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    int size() const { return count; }
    bool empty() const { return head == nullptr; }

    // O(1) append at the end; the new entry becomes current.
    void pushBack(const T& value) {
        Node* n = new Node(value);
        if (!head) head = tail = n;
        else {
            n->prev = tail;
            tail->next = n;
            tail = n;
        }
        cur = n;
        ++count;
    }

    // O(1) insert after the cursor. If the list is empty it simply appends.
    void insertAfterCurrent(const T& value) {
        if (!cur) { pushBack(value); return; }
        Node* n = new Node(value);
        n->prev = cur;
        n->next = cur->next;
        if (cur->next) cur->next->prev = n;
        else tail = n;                       // inserting after the tail
        cur->next = n;
        cur = n;
        ++count;
    }

    // O(1) delete at the cursor. The cursor moves to the next node,
    // or to the previous one if the tail was deleted.
    bool removeCurrent() {
        if (!cur) return false;
        Node* victim = cur;
        if (victim->prev) victim->prev->next = victim->next;
        else head = victim->next;            // deleting the head
        if (victim->next) victim->next->prev = victim->prev;
        else tail = victim->prev;            // deleting the tail
        cur = victim->next ? victim->next : victim->prev;
        delete victim;
        --count;
        return true;
    }

    T* current() { return cur ? &cur->data : nullptr; }
    const T* current() const { return cur ? &cur->data : nullptr; }

    bool moveFirst() { if (!head) return false; cur = head; return true; }
    bool moveLast()  { if (!tail) return false; cur = tail; return true; }
    bool movePrev()  { if (!cur || !cur->prev) return false; cur = cur->prev; return true; }
    bool moveNext()  { if (!cur || !cur->next) return false; cur = cur->next; return true; }
    bool atFirst() const { return cur && cur == head; }
    bool atLast() const { return cur && cur == tail; }

    // Moves the cursor to the first node matching pred (e.g. clicking a row).
    template <typename Pred>
    bool selectIf(Pred pred) {
        for (Node* p = head; p; p = p->next)
            if (pred(p->data)) { cur = p; return true; }
        return false;
    }

    template <typename Fn>
    void forEach(Fn fn) const {
        for (Node* p = head; p; p = p->next) fn(p->data);
    }

    // Newest first: start at the tail and walk prev pointers.
    template <typename Fn>
    void forEachReverse(Fn fn) const {
        for (Node* p = tail; p; p = p->prev) fn(p->data);
    }

    template <typename Pred>
    int countIf(Pred pred) const {
        int c = 0;
        for (Node* p = head; p; p = p->next)
            if (pred(p->data)) ++c;
        return c;
    }

    void clear() {
        Node* p = head;
        while (p) {
            Node* nx = p->next;
            delete p;
            p = nx;
        }
        head = tail = cur = nullptr;
        count = 0;
    }
};
