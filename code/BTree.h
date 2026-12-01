/**
 * @file BTree.h
 * @author Matthew Carter
 * @brief Generic in-memory B-tree supporting insert, search, delete and in-order traversal.
 *
 * Follows CLRS (4th ed.) chapter 18: section 18.2 for search and insert,
 * section 18.3 for deletion. Every node except the root holds between t-1 and
 * 2t-1 keys, and all leaves are at the same depth. Insert splits full nodes on
 * the way down; delete makes sure each child it enters has at least t keys, so
 * neither ever has to walk back up the tree.
 *
 * Because BTree is a template, all of its code lives in this header.
 */
#pragma once

#include <cstddef>
#include <functional>
#include <iostream>
#include <queue>
#include <stdexcept>
#include <sys/types.h>
#include <vector>

/**
 * @brief A B-tree that stores unique keys of type T in sorted order.
 *
 * @tparam T Key/record type. Needs a default constructor, operator<,
 *           operator== and operator<< (used by printLevels). Only the fields
 *           those operators compare act as the key.
 */
template <typename T>
class BTree {
    /**
     * @brief One node of the tree.
     *
     * Invariants: keys are sorted; a leaf has no children; an internal node has
     * exactly keys.size() + 1 children.
     */
    struct Node {
        std::vector<T> keys;          ///< Sorted keys stored in this node.
        std::vector<Node*> children;  ///< Child pointers (empty for a leaf).
        bool leaf;                    ///< True if this node has no children.
        /**
         * @brief Creates an empty node.
         * @param isLeaf true if the node has no children
         */
        explicit Node(bool isLeaf) : leaf(isLeaf) {}
    };

    Node* root_ = nullptr;   ///< nullptr while the tree is empty
    int t_;                  ///< minimum degree: nodes hold t-1 to 2t-1 keys
    std::size_t count_ = 0;  ///< number of keys stored

    /**
     * @brief Recursively searches the subtree rooted at x for key k.
     * @param x Root of the subtree to search; may be nullptr.
     * @param k Key to look for.
     * @return Pointer to the matching key inside the tree, or nullptr if not found.
     */
    const T* search(const Node* x, const T& k) const;

    /**
 * @brief Splits the full child x->children[i] into two nodes of t-1 keys each.
 *
 * The child's median key moves up into x at index i, and the new right-hand node
 * is inserted into x->children at index i+1.
 *
 * @param x Parent node; must not be full.
 * @param i Index of the full child within x->children.
 * @pre x->children[i] holds exactly 2t-1 keys.
 */
    void splitChild(Node* x, int i);

    /**
 * @brief Inserts k into the subtree rooted at x, splitting full children on the way down.
 * @param x Root of the subtree; must not be full.
 * @param k Key to insert; must not already be in the tree.
 * @pre x holds fewer than 2t-1 keys.
 */
    void insertNonFull(Node* x, const T& k);

    /**
 * @brief Recursively visits every key in the subtree rooted at x in sorted order.
 * @param x Root of the subtree; may be nullptr.
 * @param visit Function called once for each key.
 */
    void inorder(const Node* x, const std::function<void(const T&)>& visit) const;

/**
 * @brief Frees x and every node below it (children before parent).
 * @param x Root of the subtree to free; nullptr is allowed and does nothing.
 */
    void destroy(Node* x);

    // ---- deletion helpers (CLRS 18.3) ----

/**
 * @brief Finds where k is, or would be, inside one node.
 * @param x Node to look in (does not search its children).
 * @param k Key to look for.
 * @return Index of the first key that is not less than k; equals
 *         x->keys.size() if k is bigger than every key in x.
 */
    int findIndex(const Node* x, const T& k) const;

/**
 * @brief Removes k from the subtree rooted at x.
 *
 * Handles CLRS cases 1 and 2 when k is in x, and case 3 when it is not:
 * before descending, a child with only t-1 keys is given an extra key with
 * fill(), so removing from it can never leave it too small.
 *
 * @param x Root of the subtree; has at least t keys unless it is the tree's root.
 * @param k Key to remove.
 * @pre k is somewhere in this subtree (remove() checks with find() first).
 */
    void removeFrom(Node* x, const T& k);

/**
 * @brief Case 1: removes a key from a leaf.
 * @param x Leaf holding the key.
 * @param idx Index of the key to remove in x->keys.
 */
    void removeFromLeaf(Node* x, int idx);

/**
 * @brief Case 2: removes a key from an internal node.
 *
 * 2a: if the left child has at least t keys, the key is replaced by its
 * predecessor, which is then removed from the left child. 2b: otherwise, the
 * same with the successor and the right child. 2c: if both children have t-1
 * keys, they are merged around the key and the key is removed from the result.
 *
 * @param x Internal node holding the key.
 * @param idx Index of the key to remove in x->keys.
 */
    void removeFromInternal(Node* x, int idx);

/**
 * @brief Largest key in the subtree to the left of x->keys[idx].
 * @param x Internal node.
 * @param idx Index of the key whose predecessor is wanted.
 * @return A copy of the predecessor (rightmost key of the rightmost leaf
 *         under x->children[idx]).
 */
    T predecessor(const Node* x, int idx) const;

/**
 * @brief Smallest key in the subtree to the right of x->keys[idx].
 * @param x Internal node.
 * @param idx Index of the key whose successor is wanted.
 * @return A copy of the successor (leftmost key of the leftmost leaf
 *         under x->children[idx + 1]).
 */
    T successor(const Node* x, int idx) const;

/**
 * @brief Case 3: gives x->children[idx] an extra key before descending into it.
 *
 * Borrows from the left sibling if it has a spare key, otherwise from the
 * right sibling, otherwise merges with a sibling (the right one, or the left
 * one if idx is the last child).
 *
 * @param x Parent node.
 * @param idx Index of the child that has only t-1 keys.
 */
    void fill(Node* x, int idx);

/**
 * @brief Case 3a: moves one key from the left sibling into x->children[idx].
 *
 * The separator x->keys[idx-1] moves down to the front of the child and the
 * sibling's last key moves up to replace it. For internal nodes, the
 * sibling's last child pointer moves along with it.
 *
 * @param x Parent node.
 * @param idx Index of the child receiving the key; must be greater than 0.
 */
    void borrowFromPrev(Node* x, int idx);

/**
 * @brief Case 3a: moves one key from the right sibling into x->children[idx].
 *
 * Mirror image of borrowFromPrev(): the separator x->keys[idx] moves down to
 * the end of the child and the sibling's first key moves up to replace it.
 *
 * @param x Parent node.
 * @param idx Index of the child receiving the key; must be less than x->keys.size().
 */
    void borrowFromNext(Node* x, int idx);

/**
 * @brief Merges x->children[idx], x->keys[idx] and x->children[idx+1] into one node.
 *
 * The left child ends up with 2t-1 keys; x loses one key and one child
 * pointer, and the right child is deleted.
 *
 * @param x Parent node.
 * @param idx Index of the left child of the pair; both children have t-1 keys.
 */
    void merge(Node* x, int idx);

public:
    /**
    * @brief Creates an empty B-tree.
    * @param minDegree Minimum degree t; each full node holds 2t-1 keys.
    * @throws std::invalid_argument if minDegree is less than 2.
    */
    explicit BTree(int minDegree);
    
/**
 * @brief Frees every node in the tree.
 */
    ~BTree();
    BTree(const BTree&) = delete;
    BTree& operator=(const BTree&) = delete;

    /**
 * @brief Inserts a key into the tree.
 * @param k Key to insert.
 * @return true if inserted; false if an equal key was already present.
 */
    bool insert(const T& k);                  
   
    /**
 * @brief Looks up a key.
 * @param k Key to search for (only its key fields need to be set).
 * @return Pointer to the stored key, or nullptr if not found.
 * @warning The pointer can become invalid after the next insert, because splits
 *          move keys between nodes. Copy the value if you need to keep it.
 */
    const T* find(const T& k) const;

    /**
     * @brief Removes a key from the tree.
     *
     * The tree gets shorter only here: if the root runs out of keys, its single
     * child becomes the new root.
     *
     * @param k Key to remove (only its key fields need to be set).
     * @return true if removed; false if k was not in the tree.
     * @warning Like insert(), this can move keys between nodes, so pointers
     *          returned by find() earlier may no longer be valid.
     */
    bool remove(const T& k);

    /**
 * @brief Calls visit on every key in ascending order.
 * @param visit Function called once per key.
 */       
    void forEach(const std::function<void(const T&)>& visit) const;
   
    /**
 * @brief Number of keys stored in the tree.
 * @return Key count.
 */
    std::size_t size() const { return count_; }
   
    /**
 * @brief Whether the tree holds no keys.
 * @return true if the tree is empty.
 */
    bool empty() const { return root_ == nullptr; }

    /**
 * @brief Prints the tree one level per line for debugging, e.g. "[2] [6 | 8]".
 * @param os Stream to print to (e.g. std::cout).
 */
    void printLevels(std::ostream& os) const;
};

// ---------------------------------------------------------------------------

template <typename T>
BTree<T>::BTree(int minDegree) : t_(minDegree) {
    if (minDegree < 2){
        throw std::invalid_argument("minDegree must be >= 2");
    }
}

template <typename T>
BTree<T>::~BTree() { destroy(root_); }

template <typename T>
void BTree<T>::destroy(Node* x) {
    if(x == nullptr) return;
    for(Node* c : x->children){
        destroy(c);
    }
    delete x;
}

template <typename T>
const T* BTree<T>::find(const T& k) const { return search(root_, k); }

template <typename T>
const T* BTree<T>::search(const Node* x, const T& k) const {
    if(x == nullptr) return nullptr;
    int idx = 0;
    while (idx < (int)x->keys.size() && x->keys[idx] < k) {idx++;}
    if (idx < (int)x->keys.size() && x->keys[idx] == k) return &x->keys[idx];
    else if(x->leaf) return nullptr;
    return search(x->children[idx], k);
}

template <typename T>
bool BTree<T>::insert(const T& k) {
    if(find(k) != nullptr) return false;

    // if tree is empty
    if(root_ == nullptr){
        root_ = new Node(true);
        root_->keys.push_back(k);
        ++count_;
        return true;
    }

    // if node full
    if ((int)root_->keys.size() == 2 * t_ - 1) {
        Node* s = new Node(false);      
        s->children.push_back(root_);   
        root_ = s;
        splitChild(s, 0);              
    }

    insertNonFull(root_, k);
    ++count_;
    return true;
}

template <typename T>
void BTree<T>::splitChild(Node* x, int idx) {
    Node* full = x->children[idx];
    Node* buffer = new Node(full->leaf);
    T median = full->keys[t_ - 1];

    buffer->keys.assign(full->keys.begin() + t_, full->keys.end());

    if(!full->leaf){
        buffer->children.assign(full->children.begin() + t_, full->children.end());
        full->children.resize(t_);
        
    }
    

    full->keys.resize(t_ - 1);
    x->children.insert(x->children.begin() + idx +1, buffer);
    x->keys.insert(x->keys.begin() + idx, median);
    

}

template <typename T>
void BTree<T>::insertNonFull(Node* x, const T& k) {
    int idx = 0;
    while (idx < (int)x->keys.size() && x->keys[idx] < k) {idx++;}
    if(x->leaf){
        x->keys.insert(x->keys.begin() + idx, k);
    }
    else {
        if((int)x->children[idx]->keys.size() == 2*t_ - 1){
            splitChild(x, idx);
            if(x->keys[idx] < k){
                idx++;
            }
        }
        insertNonFull(x->children[idx], k);
    }
   
}

template <typename T>
void BTree<T>::forEach(const std::function<void(const T&)>& visit) const {
    inorder(root_, visit);
}

template <typename T>
void BTree<T>::inorder(const Node* x, const std::function<void(const T&)>& visit) const {
    if(x == nullptr) return;
    for(int i = 0; i < (int)x->keys.size(); i++){
        if (!x->leaf) {
            inorder(x->children[i], visit);
        }
        visit(x->keys[i]);
    }
    if (!x->leaf) {
        inorder(x->children.back(), visit);
    }
}

template <typename T>
void BTree<T>::printLevels(std::ostream& os) const {

    if (root_ == nullptr) {
        os << "empty\n";
        return;
    }

    std::queue<std::pair<const Node*, int>> q;   
    q.push({root_, 0});  
    int current_level = 0;

    while (!q.empty()) {
        auto [node, level] = q.front();
        q.pop();
        if (level != current_level) {
            os << "\n";
            current_level = level;
        }
        os << "[";
        for (std::size_t j = 0; j < node->keys.size(); j++) {
            if (j > 0) os << " | ";
            os << node->keys[j];
        }
        os << "] ";
        if (!node->leaf) {
            for (const Node* c : node->children) {
                q.push({c, level + 1});
            }
        }
    }
    os << "\n";
}

template <typename T>
bool BTree<T>::remove(const T& k) {
    if(find(k) == nullptr){
        return false;
    }

    removeFrom(root_, k);
    if (root_->keys.empty() && root_->leaf) {
        delete (root_);
        root_ = nullptr;
    }
    else if(root_->keys.empty() && !root_->leaf){
        Node* old = root_;
        root_ = root_->children[0];
        old->children.clear();
        delete old;
    }
    --count_;
    return true;
}

template <typename T>
int BTree<T>::findIndex(const Node* x, const T& k) const {
    int idx = 0;
    while (idx < (int)x->keys.size() && x->keys[idx] < k) {idx++;}
    return idx;
}

template <typename T>
void BTree<T>::removeFrom(Node* x, const T& k) {
    int idx = findIndex(x, k);
    if(idx < (int)x->keys.size() && x->keys[idx] == k){
        if (x->leaf) {
            removeFromLeaf(x, idx);
        } else {
            removeFromInternal(x, idx);
        }
        
    }else {
        bool Last = (idx == (int)x->keys.size());
        if((int)x->children[idx]->keys.size() < t_){
            fill(x, idx);
        } 
        if (Last && idx > (int)x->keys.size()) {
            removeFrom(x->children[idx-1], k);
        }else {
            removeFrom(x->children[idx], k);
        }
    
    }
}

template <typename T>
void BTree<T>::removeFromLeaf(Node* x, int idx) {
    x->keys.erase(x->keys.begin() + idx);
}

template <typename T>
void BTree<T>::removeFromInternal(Node* x, int idx) {
    if((int)x->children[idx]->keys.size() >= t_){
       T pred = predecessor(x, idx);
       x->keys[idx] = pred;
       removeFrom(x->children[idx], pred);
    }
    else if ((int)x->children[idx+1]->keys.size() >= t_) {
        T succ = successor(x, idx);
        x->keys[idx] = succ;
        removeFrom(x->children[idx + 1], succ);
    }
    else {
        T k = x->keys[idx];
        merge(x, idx);
        removeFrom(x->children[idx], k);
    }
}

template <typename T>
T BTree<T>::predecessor(const Node* x, int idx) const {
    Node* current = x->children[idx];
    while(!current->leaf){
        current = current->children.back();
    }

    return current->keys.back();
}

template <typename T>
T BTree<T>::successor(const Node* x, int idx) const {
    const Node* current = x->children[idx + 1];   // start at the RIGHT child
while (!current->leaf) {
    current = current->children.front();       // step down: FIRST child (a pointer)
}
return current->keys.front();                   // after the loop: FIRST key (a value)
}

template <typename T>
void BTree<T>::fill(Node* x, int idx) {
    if(idx > 0 && (int)x->children[idx - 1]->keys.size() >= t_) {
        borrowFromPrev(x, idx);
    }
    else if (idx < (int)x->keys.size() && (int)x->children[idx + 1]->keys.size() >= t_) {
        borrowFromNext(x, idx);
    }
    else{
        if(idx < (int)x->keys.size()){
            merge(x, idx);
        }
        else {
            merge(x, idx-1);
        }
    }
}

template <typename T>
void BTree<T>::borrowFromPrev(Node* x, int idx) {
    Node* child = x->children[idx];
    Node* sib = x->children[idx - 1];
    child->keys.insert(child->keys.begin(), x->keys[idx - 1]);
    if (!child->leaf) {
        child->children.insert(child->children.begin(), sib->children.back());
        sib->children.pop_back();
    }
    x->keys[idx - 1] = sib->keys.back();
    sib->keys.pop_back();
}

template <typename T>
void BTree<T>::borrowFromNext(Node* x, int idx) {
    Node* child = x->children[idx];
    Node* sib = x->children[idx + 1];
    child->keys.push_back(x->keys[idx]);
    if (!child->leaf) {
        child->children.push_back(sib->children.front());
        sib->children.erase(sib->children.begin());
    }
    x->keys[idx] = sib->keys.front();
    sib->keys.erase(sib->keys.begin());
}

template <typename T>
void BTree<T>::merge(Node* x, int idx) {
    Node* left  = x->children[idx];
    Node* right = x->children[idx + 1];
    left->keys.push_back(x->keys[idx]);
    left->keys.insert(left->keys.end(), right->keys.begin(), right->keys.end());

    if (!left->leaf) {
    left->children.insert(left->children.end(), right->children.begin(), right->children.end());
}

    x->keys.erase(x->keys.begin() + idx);
    x->children.erase(x->children.begin() + idx + 1);

    right->children.clear();
    delete right;
}
