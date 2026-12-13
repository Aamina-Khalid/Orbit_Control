// SinglyLinkedList.h - used by the Satellite Registry.
// Keeps head and tail so adding at the tail is O(1).
// Also provides merge sort, which is the natural O(n log n) sort for linked lists
// because it only relinks nodes (no random access needed).
#pragma once

template <typename T>
class SinglyLinkedList {
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& d) : data(d), next(nullptr) {}
    };

    Node* head = nullptr;
    Node* tail = nullptr;
    int count = 0;

public:
    SinglyLinkedList() = default;
    ~SinglyLinkedList() { clear(); }
    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;

    int size() const { return count; }
    bool empty() const { return head == nullptr; }

    // O(1): add at the tail. Returns the address of the stored record
    // (stays valid until that node is deleted, even after sorting).
    T* pushBack(const T& value) {
        Node* n = new Node(value);
        if (!head) head = tail = n;
        else { tail->next = n; tail = n; }
        ++count;
        return &n->data;
    }

    // O(n): insert so the new node ends up at position index (used by Undo
    // to put a deleted record back where it was). Index is clamped.
    T* insertAt(int index, const T& value) {
        if (index <= 0 || !head) {
            Node* n = new Node(value);
            n->next = head;
            head = n;
            if (!tail) tail = n;
            ++count;
            return &n->data;
        }
        if (index >= count) return pushBack(value);
        Node* prev = head;
        for (int i = 0; i < index - 1; ++i) prev = prev->next;
        Node* n = new Node(value);
        n->next = prev->next;
        prev->next = n;
        ++count;
        return &n->data;
    }

    // O(n) linear search.
    template <typename Pred>
    T* findIf(Pred pred) const {
        for (Node* p = head; p; p = p->next)
            if (pred(p->data)) return &p->data;
        return nullptr;
    }

    // Removes the first node that matches. Handles head, middle and tail.
    // Optionally reports the removed value and its position.
    template <typename Pred>
    bool removeIf(Pred pred, T* removedOut = nullptr, int* indexOut = nullptr) {
        Node* prev = nullptr;
        Node* cur = head;
        int index = 0;
        while (cur && !pred(cur->data)) {
            prev = cur;
            cur = cur->next;
            ++index;
        }
        if (!cur) return false;                 // not found

        if (prev == nullptr) head = cur->next;  // deleting the head
        else prev->next = cur->next;            // middle or tail
        if (cur == tail) tail = prev;           // deleting the tail

        if (removedOut) *removedOut = cur->data;
        if (indexOut) *indexOut = index;
        delete cur;
        --count;
        return true;
    }

    template <typename Fn>
    void forEach(Fn fn) const {
        for (Node* p = head; p; p = p->next) fn(p->data);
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
        head = tail = nullptr;
        count = 0;
    }

    // Merge sort: split with slow/fast pointers, sort halves, merge by relinking.
    // less(a, b) returns true when a must come before b. Stable.
    template <typename Less>
    void mergeSort(Less less) {
        head = sortNodes(head, less);
        tail = head;
        while (tail && tail->next) tail = tail->next;
    }

private:
    template <typename Less>
    static Node* sortNodes(Node* h, Less& less) {
        if (!h || !h->next) return h;
        // find middle
        Node* slow = h;
        Node* fast = h->next;
        while (fast && fast->next) {
            slow = slow->next;
            fast = fast->next->next;
        }
        Node* right = slow->next;
        slow->next = nullptr;
        Node* a = sortNodes(h, less);
        Node* b = sortNodes(right, less);
        return mergeNodes(a, b, less);
    }

    template <typename Less>
    static Node* mergeNodes(Node* a, Node* b, Less& less) {
        Node dummyStorage(T{});
        Node* t = &dummyStorage;
        while (a && b) {
            if (less(b->data, a->data)) { t->next = b; b = b->next; }
            else { t->next = a; a = a->next; }      // ties keep a first (stable)
            t = t->next;
        }
        t->next = a ? a : b;
        return dummyStorage.next;
    }
};
