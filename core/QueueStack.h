// QueueStack.h - linked Queue (FIFO) and Stack (LIFO).
// Queue: Command Queue, and the frontier of Breadth-First Search.
// Stack: Undo history, Depth-First Search, and reversing a Dijkstra path.
#pragma once

template <typename T>
class Queue {
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& d) : data(d), next(nullptr) {}
    };
    Node* front = nullptr;
    Node* rear = nullptr;
    int count = 0;

public:
    Queue() = default;
    ~Queue() { clear(); }
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    int size() const { return count; }
    bool empty() const { return front == nullptr; }

    void enqueue(const T& value) {               // O(1) at the rear
        Node* n = new Node(value);
        if (!rear) front = rear = n;
        else { rear->next = n; rear = n; }
        ++count;
    }

    bool dequeue(T& out) {                       // O(1) from the front
        if (!front) return false;
        Node* n = front;
        out = n->data;
        front = front->next;
        if (!front) rear = nullptr;
        delete n;
        --count;
        return true;
    }

    T* peek() { return front ? &front->data : nullptr; }
    const T* peek() const { return front ? &front->data : nullptr; }

    template <typename Fn>
    void forEach(Fn fn) const {
        for (Node* p = front; p; p = p->next) fn(p->data);
    }

    template <typename Pred>
    int countIf(Pred pred) const {
        int c = 0;
        for (Node* p = front; p; p = p->next)
            if (pred(p->data)) ++c;
        return c;
    }

    void clear() {
        while (front) {
            Node* n = front;
            front = front->next;
            delete n;
        }
        rear = nullptr;
        count = 0;
    }
};

template <typename T>
class Stack {
    struct Node {
        T data;
        Node* next;
        explicit Node(const T& d) : data(d), next(nullptr) {}
    };
    Node* top = nullptr;
    int count = 0;

public:
    Stack() = default;
    ~Stack() { clear(); }
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    int size() const { return count; }
    bool empty() const { return top == nullptr; }

    void push(const T& value) {                  // O(1)
        Node* n = new Node(value);
        n->next = top;
        top = n;
        ++count;
    }

    bool pop(T& out) {                           // O(1)
        if (!top) return false;
        Node* n = top;
        out = n->data;
        top = top->next;
        delete n;
        --count;
        return true;
    }

    T* peek() { return top ? &top->data : nullptr; }
    const T* peek() const { return top ? &top->data : nullptr; }

    void clear() {
        while (top) {
            Node* n = top;
            top = top->next;
            delete n;
        }
        count = 0;
    }
};
