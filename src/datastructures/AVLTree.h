#pragma once
#include "common/VcsException.h"
using namespace std;

template <typename K, typename V>
class AVLTree {
private:
    struct Node {
        K key;
        V value;
        int height;
        Node* left;
        Node* right;
        Node(const K& k, const V& v)
            : key(k), value(v), height(1), left(nullptr), right(nullptr) {}
    };

public:
    AVLTree() : root_(nullptr), size_(0) {}

    AVLTree(const AVLTree& other) : root_(cloneTree(other.root_)), size_(other.size_) {}

    AVLTree& operator=(const AVLTree& other) {
        if (this != &other) {
            destroy(root_);
            root_ = cloneTree(other.root_);
            size_ = other.size_;
        }
        return *this;
    }

    AVLTree(AVLTree&& other) noexcept : root_(other.root_), size_(other.size_) {
        other.root_ = nullptr;
        other.size_ = 0;
    }

    AVLTree& operator=(AVLTree&& other) noexcept {
        if (this != &other) {
            destroy(root_);
            root_ = other.root_;
            size_ = other.size_;
            other.root_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    ~AVLTree() { destroy(root_); }

    int size() const { return size_; }
    bool isEmpty() const { return size_ == 0; }
    int height() const { return heightOf(root_); }

    bool put(const K& key, const V& value) {
        bool added = false;
        root_ = insert(root_, key, value, added);
        if (added) size_++;
        return added;
    }

    V* find(const K& key) {
        Node* n = findNode(key);
        return n == nullptr ? nullptr : &n->value;
    }

    const V* find(const K& key) const {
        Node* n = findNode(key);
        return n == nullptr ? nullptr : &n->value;
    }

    V& get(const K& key) {
        Node* n = findNode(key);
        if (n == nullptr) throw KeyNotFoundException();
        return n->value;
    }

    const V& get(const K& key) const {
        Node* n = findNode(key);
        if (n == nullptr) throw KeyNotFoundException();
        return n->value;
    }

    bool contains(const K& key) const { return findNode(key) != nullptr; }

    bool remove(const K& key) {
        bool removed = false;
        root_ = erase(root_, key, removed);
        if (removed) size_--;
        return removed;
    }

    void clear() {
        destroy(root_);
        root_ = nullptr;
        size_ = 0;
    }

    template <typename Fn>
    void forEach(Fn fn) const {
        inorder(root_, fn);
    }

    bool isBalanced() const {
        int h = 0;
        return checkNode(root_, h);
    }

private:
    Node* root_;
    int size_;

    static int heightOf(Node* n) { return n == nullptr ? 0 : n->height; }

    static void update(Node* n) {
        int l = heightOf(n->left);
        int r = heightOf(n->right);
        n->height = (l > r ? l : r) + 1;
    }

    static int balanceOf(Node* n) { return heightOf(n->left) - heightOf(n->right); }

    static Node* rotateRight(Node* y) {
        Node* x = y->left;
        y->left = x->right;
        x->right = y;
        update(y);
        update(x);
        return x;
    }

    static Node* rotateLeft(Node* x) {
        Node* y = x->right;
        x->right = y->left;
        y->left = x;
        update(x);
        update(y);
        return y;
    }

    static Node* rebalance(Node* n) {
        update(n);
        int balance = balanceOf(n);
        if (balance > 1) {
            if (balanceOf(n->left) < 0) n->left = rotateLeft(n->left);
            return rotateRight(n);
        }
        if (balance < -1) {
            if (balanceOf(n->right) > 0) n->right = rotateRight(n->right);
            return rotateLeft(n);
        }
        return n;
    }

    Node* findNode(const K& key) const {
        Node* cur = root_;
        while (cur != nullptr) {
            if (key < cur->key) cur = cur->left;
            else if (cur->key < key) cur = cur->right;
            else return cur;
        }
        return nullptr;
    }

    Node* insert(Node* n, const K& key, const V& value, bool& added) {
        if (n == nullptr) {
            added = true;
            return new Node(key, value);
        }
        if (key < n->key) {
            n->left = insert(n->left, key, value, added);
        } else if (n->key < key) {
            n->right = insert(n->right, key, value, added);
        } else {
            n->value = value;
            return n;
        }
        return rebalance(n);
    }

    Node* detachMin(Node* n, Node*& minNode) {
        if (n->left == nullptr) {
            minNode = n;
            return n->right;
        }
        n->left = detachMin(n->left, minNode);
        return rebalance(n);
    }

    Node* erase(Node* n, const K& key, bool& removed) {
        if (n == nullptr) return nullptr;
        if (key < n->key) {
            n->left = erase(n->left, key, removed);
        } else if (n->key < key) {
            n->right = erase(n->right, key, removed);
        } else {
            removed = true;
            Node* l = n->left;
            Node* r = n->right;
            if (l == nullptr || r == nullptr) {
                delete n;
                return l != nullptr ? l : r;
            }
            Node* minNode = nullptr;
            Node* newRight = detachMin(r, minNode);
            minNode->left = l;
            minNode->right = newRight;
            delete n;
            return rebalance(minNode);
        }
        return rebalance(n);
    }

    static void destroy(Node* n) {
        if (n == nullptr) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    static Node* cloneTree(Node* n) {
        if (n == nullptr) return nullptr;
        Node* copy = new Node(n->key, n->value);
        copy->height = n->height;
        copy->left = cloneTree(n->left);
        copy->right = cloneTree(n->right);
        return copy;
    }

    template <typename Fn>
    static void inorder(Node* n, Fn& fn) {
        if (n == nullptr) return;
        inorder(n->left, fn);
        fn(n->key, n->value);
        inorder(n->right, fn);
    }

    static bool checkNode(Node* n, int& h) {
        if (n == nullptr) {
            h = 0;
            return true;
        }
        int lh = 0;
        int rh = 0;
        if (!checkNode(n->left, lh)) return false;
        if (!checkNode(n->right, rh)) return false;
        int diff = lh - rh;
        if (diff > 1 || diff < -1) return false;
        h = (lh > rh ? lh : rh) + 1;
        return n->height == h;
    }
};