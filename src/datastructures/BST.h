#pragma once
#include "common/VcsException.h"
#include "datastructures/MyArrayList.h"
using namespace std;

template <typename K, typename V>
class BST {
private:
    struct Node {
        K key;
        V value;
        Node* left;
        Node* right;
        Node(const K& k, const V& v) : key(k), value(v), left(nullptr), right(nullptr) {}
    };

public:
    BST() : root_(nullptr), size_(0) {}

    BST(const BST& other) : root_(nullptr), size_(0) { copyFrom(other); }

    BST& operator=(const BST& other) {
        if (this != &other) {
            clear();
            copyFrom(other);
        }
        return *this;
    }

    BST(BST&& other) noexcept : root_(other.root_), size_(other.size_) {
        other.root_ = nullptr;
        other.size_ = 0;
    }

    BST& operator=(BST&& other) noexcept {
        if (this != &other) {
            clear();
            root_ = other.root_;
            size_ = other.size_;
            other.root_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    ~BST() { clear(); }

    int size() const { return size_; }
    bool isEmpty() const { return size_ == 0; }

    bool insert(const K& key, const V& value) {
        if (root_ == nullptr) {
            root_ = new Node(key, value);
            size_ = 1;
            return true;
        }
        Node* cur = root_;
        while (true) {
            if (key < cur->key) {
                if (cur->left == nullptr) {
                    cur->left = new Node(key, value);
                    size_++;
                    return true;
                }
                cur = cur->left;
            } else if (cur->key < key) {
                if (cur->right == nullptr) {
                    cur->right = new Node(key, value);
                    size_++;
                    return true;
                }
                cur = cur->right;
            } else {
                return false;
            }
        }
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
        Node* parent = nullptr;
        Node* cur = root_;
        while (cur != nullptr) {
            if (key < cur->key) {
                parent = cur;
                cur = cur->left;
            } else if (cur->key < key) {
                parent = cur;
                cur = cur->right;
            } else {
                break;
            }
        }
        if (cur == nullptr) return false;

        Node* replacement = nullptr;
        if (cur->left != nullptr && cur->right != nullptr) {
            Node* successorParent = cur;
            Node* successor = cur->right;
            while (successor->left != nullptr) {
                successorParent = successor;
                successor = successor->left;
            }
            if (successorParent != cur) {
                successorParent->left = successor->right;
                successor->right = cur->right;
            }
            successor->left = cur->left;
            replacement = successor;
        } else {
            replacement = cur->left != nullptr ? cur->left : cur->right;
        }

        if (parent == nullptr) root_ = replacement;
        else if (parent->left == cur) parent->left = replacement;
        else parent->right = replacement;

        delete cur;
        size_--;
        return true;
    }

    void clear() {
        if (root_ == nullptr) return;
        MyArrayList<Node*> stack;
        stack.add(root_);
        while (!stack.isEmpty()) {
            Node* n = stack.removeAt(stack.size() - 1);
            if (n->left != nullptr) stack.add(n->left);
            if (n->right != nullptr) stack.add(n->right);
            delete n;
        }
        root_ = nullptr;
        size_ = 0;
    }

    template <typename Fn>
    void forEach(Fn fn) const {
        MyArrayList<Node*> stack;
        Node* cur = root_;
        while (cur != nullptr || !stack.isEmpty()) {
            while (cur != nullptr) {
                stack.add(cur);
                cur = cur->left;
            }
            cur = stack.removeAt(stack.size() - 1);
            fn(cur->key, cur->value);
            cur = cur->right;
        }
    }

    int height() const {
        if (root_ == nullptr) return 0;
        MyArrayList<Node*> nodes;
        MyArrayList<int> depths;
        nodes.add(root_);
        depths.add(1);
        int best = 0;
        while (!nodes.isEmpty()) {
            Node* n = nodes.removeAt(nodes.size() - 1);
            int d = depths.removeAt(depths.size() - 1);
            if (d > best) best = d;
            if (n->left != nullptr) {
                nodes.add(n->left);
                depths.add(d + 1);
            }
            if (n->right != nullptr) {
                nodes.add(n->right);
                depths.add(d + 1);
            }
        }
        return best;
    }

private:
    Node* root_;
    int size_;

    Node* findNode(const K& key) const {
        Node* cur = root_;
        while (cur != nullptr) {
            if (key < cur->key) cur = cur->left;
            else if (cur->key < key) cur = cur->right;
            else return cur;
        }
        return nullptr;
    }

    void copyFrom(const BST& other) {
        if (other.root_ == nullptr) return;
        MyArrayList<Node*> stack;
        stack.add(other.root_);
        while (!stack.isEmpty()) {
            Node* n = stack.removeAt(stack.size() - 1);
            insert(n->key, n->value);
            if (n->right != nullptr) stack.add(n->right);
            if (n->left != nullptr) stack.add(n->left);
        }
    }
};