// AVLTree.h - self-balancing Binary Search Tree, used as the Satellite ID Index.
// The registry list is O(n) to search; this index finds an ID in O(log n).
// AVL rule: for every node, |height(left) - height(right)| <= 1.
// After each insert/delete we walk back up and fix any node that breaks the
// rule with a single or double rotation.
// In-order traversal (left, node, right) visits IDs in sorted order.
#pragma once

template <typename K, typename V>
class AVLTree {
    struct Node {
        K key;
        V value;
        int height;
        Node* left;
        Node* right;
        Node(const K& k, const V& v) : key(k), value(v), height(1), left(nullptr), right(nullptr) {}
    };

    Node* root = nullptr;
    int count = 0;
    int rotations = 0;   // total rotations performed (shown in the GUI)

public:
    AVLTree() = default;
    ~AVLTree() { clear(); }
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    int size() const { return count; }
    bool empty() const { return root == nullptr; }
    int height() const { return h(root); }
    int rotationCount() const { return rotations; }

    // Returns false if the key already exists.
    bool insert(const K& key, const V& value) {
        bool inserted = false;
        root = insertNode(root, key, value, inserted);
        if (inserted) ++count;
        return inserted;
    }

    bool remove(const K& key) {
        bool removed = false;
        root = removeNode(root, key, removed);
        if (removed) --count;
        return removed;
    }

    // Iterative BST search. Reports how many nodes were compared.
    V* find(const K& key, int* comparisons = nullptr) const {
        Node* n = root;
        int c = 0;
        while (n) {
            ++c;
            if (key < n->key) n = n->left;
            else if (n->key < key) n = n->right;
            else { if (comparisons) *comparisons = c; return &n->value; }
        }
        if (comparisons) *comparisons = c;
        return nullptr;
    }

    // Calls fn(key) for each node on the search path from the root.
    template <typename Fn>
    void searchPath(const K& key, Fn fn) const {
        Node* n = root;
        while (n) {
            fn(n->key);
            if (key < n->key) n = n->left;
            else if (n->key < key) n = n->right;
            else return;
        }
    }

    // Sorted order: left subtree, node, right subtree.
    template <typename Fn>
    void inOrder(Fn fn) const { inOrderNode(root, fn); }

    // Root, left, right (the order a tree would be copied in).
    template <typename Fn>
    void preOrder(Fn fn) const { preOrderNode(root, fn); }

    // For drawing: x = in-order position, y = depth.
    // fn(key, value, depth, x, leftChildX, rightChildX, balanceFactor); child x is -1 if absent.
    template <typename Fn>
    void layout(Fn fn) const {
        int counter = 0;
        layoutNode(root, 0, counter, fn);
    }

    void clear() {
        destroy(root);
        root = nullptr;
        count = 0;
    }

private:
    static int h(Node* n) { return n ? n->height : 0; }
    static int bal(Node* n) { return n ? h(n->left) - h(n->right) : 0; }
    static void update(Node* n) {
        int hl = h(n->left), hr = h(n->right);
        n->height = 1 + (hl > hr ? hl : hr);
    }

    // Right rotation (left-left case):
    //      y              x      |
    //     / \            / \     |
    //    x   C   ==>    A   y    |
    //   / \                / \   |
    //  A   B              B   C  |
    Node* rotateRight(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        x->right = y;
        update(y);
        update(x);
        ++rotations;
        return x;
    }

    Node* rotateLeft(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        y->left = x;
        update(x);
        update(y);
        ++rotations;
        return y;
    }

    Node* rebalance(Node* n) {
        update(n);
        int b = bal(n);
        if (b > 1) {                                  // left heavy
            if (bal(n->left) < 0) n->left = rotateLeft(n->left);    // Left-Right case
            return rotateRight(n);                                   // Left-Left case
        }
        if (b < -1) {                                 // right heavy
            if (bal(n->right) > 0) n->right = rotateRight(n->right); // Right-Left case
            return rotateLeft(n);                                    // Right-Right case
        }
        return n;
    }

    Node* insertNode(Node* n, const K& key, const V& value, bool& inserted) {
        if (!n) { inserted = true; return new Node(key, value); }
        if (key < n->key) n->left = insertNode(n->left, key, value, inserted);
        else if (n->key < key) n->right = insertNode(n->right, key, value, inserted);
        else { inserted = false; return n; }          // duplicate key
        return rebalance(n);
    }

    Node* removeNode(Node* n, const K& key, bool& removed) {
        if (!n) return nullptr;
        if (key < n->key) n->left = removeNode(n->left, key, removed);
        else if (n->key < key) n->right = removeNode(n->right, key, removed);
        else {
            removed = true;
            if (!n->left || !n->right) {              // 0 or 1 child
                Node* child = n->left ? n->left : n->right;
                delete n;
                return child;
            }
            // 2 children: copy the in-order successor, then delete it from the right subtree
            Node* s = n->right;
            while (s->left) s = s->left;
            K succKey = s->key;
            n->key = s->key;
            n->value = s->value;
            bool dummy = false;
            n->right = removeNode(n->right, succKey, dummy);
        }
        return rebalance(n);
    }

    template <typename Fn>
    static void inOrderNode(Node* n, Fn& fn) {
        if (!n) return;
        inOrderNode(n->left, fn);
        fn(n->key, n->value);
        inOrderNode(n->right, fn);
    }

    template <typename Fn>
    static void preOrderNode(Node* n, Fn& fn) {
        if (!n) return;
        fn(n->key, n->value);
        preOrderNode(n->left, fn);
        preOrderNode(n->right, fn);
    }

    template <typename Fn>
    static int layoutNode(Node* n, int depth, int& counter, Fn& fn) {
        if (!n) return -1;
        int lx = layoutNode(n->left, depth + 1, counter, fn);
        int x = counter++;
        int rx = layoutNode(n->right, depth + 1, counter, fn);
        fn(n->key, n->value, depth, x, lx, rx, bal(n));
        return x;
    }

    static void destroy(Node* n) {           // post-order delete
        if (!n) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }
};
