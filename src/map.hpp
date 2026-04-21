/**
* implement a container like std::map
*/
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

// only for std::less<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<
   class Key,
   class T,
   class Compare = std::less<Key>
   > class map {
  public:
   typedef pair<const Key, T> value_type;

  private:
   struct Node {
     value_type kv;
     Node *left, *right, *parent;
     int h;
     Node(const value_type &v, Node *p) : kv(v), left(nullptr), right(nullptr), parent(p), h(1) {}
   };

   Node *root = nullptr;
   size_t n = 0;
   Compare comp;

   static int height(Node *x) { return x ? x->h : 0; }
   static void update(Node *x) { if (x) x->h = 1 + (height(x->left) > height(x->right) ? height(x->left) : height(x->right)); }
   static int bf(Node *x) { return x ? height(x->left) - height(x->right) : 0; }

   Node *rotateRight(Node *y) {
     Node *x = y->left;
     Node *T2 = x->right;
     x->right = y; y->parent = x;
     y->left = T2; if (T2) T2->parent = y;
     update(y); update(x);
     return x;
   }
   Node *rotateLeft(Node *x) {
     Node *y = x->right;
     Node *T2 = y->left;
     y->left = x; x->parent = y;
     x->right = T2; if (T2) T2->parent = x;
     update(x); update(y);
     return y;
   }

   Node *rebalance(Node *x) {
     update(x);
     int b = bf(x);
     if (b > 1) {
       if (bf(x->left) < 0) { x->left = rotateLeft(x->left); x->left->parent = x; }
       Node *nx = rotateRight(x); return nx;
     } else if (b < -1) {
       if (bf(x->right) > 0) { x->right = rotateRight(x->right); x->right->parent = x; }
       Node *nx = rotateLeft(x); return nx;
     }
     return x;
   }

   Node *minNode(Node *x) const { while (x && x->left) x = x->left; return x; }
   Node *maxNode(Node *x) const { while (x && x->right) x = x->right; return x; }

   Node *insertNode(Node *cur, const value_type &v, Node *parent, bool &inserted, Node *&placed) {
     if (!cur) { inserted = true; placed = new Node(v, parent); return placed; }
     if (comp(v.first, cur->kv.first)) {
       cur->left = insertNode(cur->left, v, cur, inserted, placed);
       cur->left->parent = cur;
     } else if (comp(cur->kv.first, v.first)) {
       cur->right = insertNode(cur->right, v, cur, inserted, placed);
       cur->right->parent = cur;
     } else { inserted = false; placed = cur; return cur; }
     Node *res = rebalance(cur); res->parent = parent; return res;
   }

   Node *detachMin(Node *cur, Node *&min, Node *parent) {
     if (!cur) return nullptr;
     if (!cur->left) {
       min = cur;
       Node *newSub = cur->right;
       if (newSub) newSub->parent = parent;
       // detach min, do not delete
       return newSub;
     }
     cur->left = detachMin(cur->left, min, cur);
     if (cur->left) cur->left->parent = cur;
     Node *res = rebalance(cur); res->parent = parent; return res;
   }

   Node *eraseNode(Node *cur, const Key &key, bool &removed) {
     if (!cur) return nullptr;
     if (comp(key, cur->kv.first)) {
       cur->left = eraseNode(cur->left, key, removed); if (cur->left) cur->left->parent = cur;
     } else if (comp(cur->kv.first, key)) {
       cur->right = eraseNode(cur->right, key, removed); if (cur->right) cur->right->parent = cur;
     } else {
       removed = true;
       if (!cur->left || !cur->right) {
         Node *child = cur->left ? cur->left : cur->right;
         if (child) child->parent = cur->parent;
         delete cur; return child;
       } else {
         Node *min = nullptr;
         Node *newRight = detachMin(cur->right, min, cur);
         // min is detached from right subtree
         min->left = cur->left; if (min->left) min->left->parent = min;
         min->right = newRight; if (min->right) min->right->parent = min;
         min->parent = cur->parent;
         delete cur;
         update(min);
         Node *res = rebalance(min);
         return res;
       }
     }
     Node *res = rebalance(cur);
     return res;
   }

   Node *findNode(const Key &key) const {
     Node *cur = root;
     while (cur) {
       if (comp(key, cur->kv.first)) cur = cur->left;
       else if (comp(cur->kv.first, key)) cur = cur->right;
       else return cur;
     }
     return nullptr;
   }

   void clearNode(Node *x) { if (!x) return; clearNode(x->left); clearNode(x->right); delete x; }

   Node *clone(Node *src, Node *parent) {
     if (!src) return nullptr;
     Node *x = new Node(src->kv, parent);
     x->left = clone(src->left, x);
     x->right = clone(src->right, x);
     update(x);
     return x;
   }

  public:
   class const_iterator;
   class iterator {
      private:
       map *owner = nullptr;
       Node *node = nullptr;
      public:
       iterator() {}
       iterator(map *o, Node *p) : owner(o), node(p) {}
       iterator(const iterator &other) : owner(other.owner), node(other.node) {}

       iterator operator++(int) { if (!owner || (!node && !owner->root)) throw invalid_iterator(); iterator tmp = *this; ++(*this); return tmp; }
       iterator &operator++() {
         if (!owner) throw invalid_iterator();
         if (!node) throw invalid_iterator();
         if (node->right) { node = owner->minNode(node->right); return *this; }
         Node *p = node->parent;
         while (p && node == p->right) { node = p; p = p->parent; }
         node = p; return *this;
       }
       iterator operator--(int) { iterator tmp = *this; --(*this); return tmp; }
       iterator &operator--() {
         if (!owner) throw invalid_iterator();
         if (!node) { if (!owner->root) throw invalid_iterator(); node = owner->maxNode(owner->root); return *this; }
         if (node->left) { node = owner->maxNode(node->left); return *this; }
         Node *p = node->parent;
         while (p && node == p->left) { node = p; p = p->parent; }
         if (!p) throw invalid_iterator();
         node = p; return *this;
       }

       value_type &operator*() const { if (!node) throw invalid_iterator(); return node->kv; }
       value_type *operator->() const noexcept { return node ? &node->kv : nullptr; }

       bool operator==(const iterator &rhs) const { return owner == rhs.owner && node == rhs.node; }
       bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
       bool operator==(const const_iterator &rhs) const { return owner == rhs.owner && node == rhs.node; }
       bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }

       friend class const_iterator;
       friend class map;
   };

   class const_iterator {
      private:
       const map *owner = nullptr;
       const Node *node = nullptr;
      public:
       const_iterator() {}
       const_iterator(const map *o, const Node *p) : owner(o), node(p) {}
       const_iterator(const const_iterator &other) : owner(other.owner), node(other.node) {}
       const_iterator(const iterator &other) : owner(other.owner), node(other.node) {}

       const_iterator operator++(int) { const_iterator tmp = *this; ++(*this); return tmp; }
       const_iterator &operator++() {
         if (!owner) throw invalid_iterator();
         if (!node) throw invalid_iterator();
         if (node->right) { node = owner->minNode(node->right); return *this; }
         const Node *p = node->parent; const Node *cur = node;
         while (p && cur == p->right) { cur = p; p = p->parent; }
         node = p; return *this;
       }
       const_iterator operator--(int) { const_iterator tmp = *this; --(*this); return tmp; }
       const_iterator &operator--() {
         if (!owner) throw invalid_iterator();
         if (!node) { if (!owner->root) throw invalid_iterator(); node = owner->maxNode(owner->root); return *this; }
         if (node->left) { node = owner->maxNode(node->left); return *this; }
         const Node *p = node->parent; const Node *cur = node;
         while (p && cur == p->left) { cur = p; p = p->parent; }
         if (!p) throw invalid_iterator();
         node = p; return *this;
       }

       const value_type &operator*() const { if (!node) throw invalid_iterator(); return node->kv; }
       const value_type *operator->() const noexcept { return node ? &node->kv : nullptr; }

       bool operator==(const const_iterator &rhs) const { return owner == rhs.owner && node == rhs.node; }
       bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
       bool operator==(const iterator &rhs) const { return owner == rhs.owner && node == rhs.node; }
       bool operator!=(const iterator &rhs) const { return !(*this == rhs); }

       friend class map;
   };

   map() {}
   map(const map &other) : root(nullptr), n(other.n), comp(other.comp) { root = clone(other.root, nullptr); }
   map &operator=(const map &other) {
     if (this == &other) return *this;
     clear(); comp = other.comp; n = other.n; root = clone(other.root, nullptr); return *this;
   }
   ~map() { clear(); }

   T &at(const Key &key) { Node *x = findNode(key); if (!x) throw index_out_of_bound(); return x->kv.second; }
   const T &at(const Key &key) const { Node *x = findNode(key); if (!x) throw index_out_of_bound(); return x->kv.second; }

   T &operator[](const Key &key) {
     Node *x = findNode(key);
     if (x) return x->kv.second;
     value_type v(key, T()); bool inserted = false; Node *placed = nullptr;
     root = insertNode(root, v, nullptr, inserted, placed);
     if (root) root->parent = nullptr; if (inserted) ++n; return placed->kv.second;
   }
   const T &operator[](const Key &key) const { Node *x = findNode(key); if (!x) throw index_out_of_bound(); return x->kv.second; }

   iterator begin() { return iterator(this, minNode(root)); }
   const_iterator cbegin() const { return const_iterator(this, minNode(root)); }
   iterator end() { return iterator(this, nullptr); }
   const_iterator cend() const { return const_iterator(this, nullptr); }

   bool empty() const { return n == 0; }
   size_t size() const { return n; }

   void clear() { clearNode(root); root = nullptr; n = 0; }

   pair<iterator, bool> insert(const value_type &value) {
     bool inserted = false; Node *placed = nullptr;
     root = insertNode(root, value, nullptr, inserted, placed);
     if (root) root->parent = nullptr; if (inserted) ++n;
     return pair<iterator, bool>(iterator(this, placed), inserted);
   }

   void erase(iterator pos) {
     if (pos.owner != this || (!pos.node && !root)) throw invalid_iterator();
     if (!pos.node) throw invalid_iterator(); bool removed = false;
     root = eraseNode(root, pos.node->kv.first, removed);
     if (root) root->parent = nullptr; if (!removed) throw invalid_iterator(); --n;
   }

   size_t count(const Key &key) const { return findNode(key) ? 1 : 0; }
   iterator find(const Key &key) { return iterator(this, findNode(key)); }
   const_iterator find(const Key &key) const { return const_iterator(this, findNode(key)); }
};

}

#endif
