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
   class Compare = std::less <Key>
   > class map {
  public:
   typedef pair<const Key, T> value_type;

  private:
   struct Node {
      value_type data;
      Node *parent;
      Node *left;
      Node *right;
      int height;

      Node(const value_type &d, Node *p = nullptr)
          : data(d), parent(p), left(nullptr), right(nullptr), height(1) {}
   };

   Node *root_node;
   Node *head;  // sentinel node (raw memory, data field never constructed)
   size_t count_size;
   Compare comp;

   int get_height(Node *x) const { return x ? x->height : 0; }

   int get_balance(Node *x) const { return get_height(x->left) - get_height(x->right); }

   void update_height(Node *x) {
      int lh = get_height(x->left);
      int rh = get_height(x->right);
      x->height = 1 + (lh > rh ? lh : rh);
   }

   Node* rotate_right(Node *y) {
      Node *x = y->left;
      Node *T2 = x->right;
      x->right = y;
      y->left = T2;
      if (T2) T2->parent = y;
      x->parent = y->parent;
      y->parent = x;
      update_height(y);
      update_height(x);
      return x;
   }

   Node* rotate_left(Node *x) {
      Node *y = x->right;
      Node *T2 = y->left;
      y->left = x;
      x->right = T2;
      if (T2) T2->parent = x;
      y->parent = x->parent;
      x->parent = y;
      update_height(x);
      update_height(y);
      return y;
   }

   Node* rebalance(Node *x) {
      update_height(x);
      int balance = get_balance(x);
      if (balance > 1) {
         if (get_balance(x->left) < 0) {
            x->left = rotate_left(x->left);
            x->left->parent = x;
         }
         return rotate_right(x);
      }
      if (balance < -1) {
         if (get_balance(x->right) > 0) {
            x->right = rotate_right(x->right);
            x->right->parent = x;
         }
         return rotate_left(x);
      }
      return x;
   }

   Node* insert_node(Node *x, const value_type &value, bool &inserted, Node *parent) {
      if (!x) {
         inserted = true;
         return new Node(value, parent);
      }
      if (comp(value.first, x->data.first)) {
         x->left = insert_node(x->left, value, inserted, x);
         x->left->parent = x;
      } else if (comp(x->data.first, value.first)) {
         x->right = insert_node(x->right, value, inserted, x);
         x->right->parent = x;
      } else {
         inserted = false;
         return x;
      }
      return rebalance(x);
   }

   Node* find_node(Node *x, const Key &key) const {
      if (!x) return nullptr;
      if (comp(key, x->data.first)) return find_node(x->left, key);
      if (comp(x->data.first, key)) return find_node(x->right, key);
      return x;
   }

   Node* find_min(Node *x) const {
      if (!x) return nullptr;
      while (x->left) x = x->left;
      return x;
   }

   Node* find_max(Node *x) const {
      if (!x) return nullptr;
      while (x->right) x = x->right;
      return x;
   }

   Node* get_successor(Node *x) const {
      if (x->right) return find_min(x->right);
      Node *y = x->parent;
      while (y && x == y->right) {
         x = y;
         y = y->parent;
      }
      return y;
   }

   Node* get_predecessor(Node *x) const {
      if (x->left) return find_max(x->left);
      Node *y = x->parent;
      while (y && x == y->left) {
         x = y;
         y = y->parent;
      }
      return y;
   }

   Node* erase_node(Node *x, Node *target) {
      if (!x) return nullptr;
      if (target == x) {
         if (!x->left || !x->right) {
            Node *child = x->left ? x->left : x->right;
            if (child) child->parent = x->parent;
            delete x;
            return child;
         }
         Node *succ = find_min(x->right);
         // Replace x->data with succ->data via placement new (const Key cannot be assigned)
         x->data.~value_type();
         new (&const_cast<Key&>(x->data.first)) const Key(succ->data.first);
         new (&x->data.second) T(succ->data.second);
         x->right = erase_node(x->right, succ);
         if (x->right) x->right->parent = x;
      } else if (comp(target->data.first, x->data.first)) {
         x->left = erase_node(x->left, target);
         if (x->left) x->left->parent = x;
      } else {
         x->right = erase_node(x->right, target);
         if (x->right) x->right->parent = x;
      }
      return rebalance(x);
   }

   void destroy_tree(Node *x) {
      if (!x) return;
      destroy_tree(x->left);
      destroy_tree(x->right);
      delete x;
   }

   void copy_tree(Node *&dest, Node *src, Node *parent) {
      if (!src) { dest = nullptr; return; }
      dest = new Node(src->data, parent);
      dest->height = src->height;
      copy_tree(dest->left, src->left, dest);
      copy_tree(dest->right, src->right, dest);
   }

   void fix_header() {
      if (!root_node) {
         head->parent = nullptr;
         head->left = head;
         head->right = head;
      } else {
         head->parent = nullptr;
         root_node->parent = head;
         head->left = find_min(root_node);
         head->right = find_max(root_node);
      }
   }

  public:
   class const_iterator;
   class iterator {
      friend class map<Key, T, Compare>;
      friend class const_iterator;
     private:
      Node *node;
      map *owner;
     public:
      iterator() : node(nullptr), owner(nullptr) {}
      iterator(Node *n, map *o) : node(n), owner(o) {}

      iterator(const iterator &other) : node(other.node), owner(other.owner) {}

      iterator operator++(int) {
         iterator tmp(*this);
         ++(*this);
         return tmp;
      }

      iterator &operator++() {
         if (!node || !owner) throw invalid_iterator();
         if (node == owner->head) throw invalid_iterator();
         node = owner->get_successor(node);
         if (!node) node = owner->head;
         return *this;
      }

      iterator operator--(int) {
         iterator tmp(*this);
         --(*this);
         return tmp;
      }

      iterator &operator--() {
         if (!node || !owner) throw invalid_iterator();
         if (node == owner->head) {
            node = owner->head->right;
            if (!node || node == owner->head) throw invalid_iterator();
            return *this;
         }
         node = owner->get_predecessor(node);
         if (!node) throw invalid_iterator();
         return *this;
      }

      value_type &operator*() const {
         if (!node || !owner || node == owner->head) throw invalid_iterator();
         return node->data;
      }

      bool operator==(const iterator &rhs) const { return node == rhs.node && owner == rhs.owner; }
      bool operator==(const const_iterator &rhs) const { return node == rhs.node; }

      bool operator!=(const iterator &rhs) const { return !(*this == rhs); }
      bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }

      value_type *operator->() const noexcept {
         return &node->data;
      }
   };

   class const_iterator {
      friend class map<Key, T, Compare>;
     private:
      Node *node;
      const map *owner;
     public:
      const_iterator() : node(nullptr), owner(nullptr) {}
      const_iterator(Node *n, const map *o) : node(n), owner(o) {}
      const_iterator(const const_iterator &other) : node(other.node), owner(other.owner) {}
      const_iterator(const iterator &other) : node(other.node), owner(other.owner) {}

      const_iterator operator++(int) {
         const_iterator tmp(*this);
         ++(*this);
         return tmp;
      }

      const_iterator &operator++() {
         if (!node || !owner) throw invalid_iterator();
         if (node == const_cast<map*>(owner)->head) throw invalid_iterator();
         node = owner->get_successor(node);
         if (!node) node = const_cast<Node*>(const_cast<map*>(owner)->head);
         return *this;
      }

      const_iterator operator--(int) {
         const_iterator tmp(*this);
         --(*this);
         return tmp;
      }

      const_iterator &operator--() {
         if (!node || !owner) throw invalid_iterator();
         map *o = const_cast<map*>(owner);
         if (node == o->head) {
            node = o->head->right;
            if (!node || node == o->head) throw invalid_iterator();
            return *this;
         }
         node = owner->get_predecessor(node);
         if (!node) throw invalid_iterator();
         return *this;
      }

      const value_type &operator*() const {
         if (!node || !owner || node == const_cast<map*>(owner)->head) throw invalid_iterator();
         return node->data;
      }

      bool operator==(const const_iterator &rhs) const { return node == rhs.node && owner == rhs.owner; }
      bool operator==(const iterator &rhs) const { return node == rhs.node; }

      bool operator!=(const const_iterator &rhs) const { return !(*this == rhs); }
      bool operator!=(const iterator &rhs) const { return !(*this == rhs); }

      const value_type *operator->() const noexcept {
         return &node->data;
      }
   };

   map() {
      // Allocate raw memory for sentinel node; data field is never constructed.
      head = static_cast<Node*>(::operator new(sizeof(Node)));
      head->parent = nullptr;
      head->left = head;
      head->right = head;
      root_node = nullptr;
      count_size = 0;
   }

   map(const map &other) {
      head = static_cast<Node*>(::operator new(sizeof(Node)));
      head->parent = nullptr;
      head->left = nullptr;
      head->right = nullptr;
      root_node = nullptr;
      count_size = 0;
      copy_tree(root_node, other.root_node, head);
      if (root_node) root_node->parent = head;
      count_size = other.count_size;
      fix_header();
   }

   map &operator=(const map &other) {
      if (this == &other) return *this;
      clear();
      copy_tree(root_node, other.root_node, head);
      if (root_node) root_node->parent = head;
      count_size = other.count_size;
      fix_header();
      return *this;
   }

   ~map() {
      destroy_tree(root_node);
      ::operator delete(head);
   }

   T &at(const Key &key) {
      Node *x = find_node(root_node, key);
      if (!x) throw index_out_of_bound();
      return x->data.second;
   }

   const T &at(const Key &key) const {
      Node *x = find_node(root_node, key);
      if (!x) throw index_out_of_bound();
      return x->data.second;
   }

   T &operator[](const Key &key) {
      Node *x = find_node(root_node, key);
      if (x) return x->data.second;
      bool inserted;
      value_type v(key, T());
      root_node = insert_node(root_node, v, inserted, nullptr);
      if (root_node) root_node->parent = head;
      fix_header();
      count_size++;
      x = find_node(root_node, key);
      return x->data.second;
   }

   const T &operator[](const Key &key) const {
      Node *x = find_node(root_node, key);
      if (!x) throw index_out_of_bound();
      return x->data.second;
   }

   iterator begin() {
      if (head->left == head) return end();
      return iterator(head->left, this);
   }

   const_iterator cbegin() const {
      if (head->left == head) return cend();
      return const_iterator(const_cast<Node*>(head->left), this);
   }

   iterator end() { return iterator(head, this); }

   const_iterator cend() const { return const_iterator(const_cast<Node*>(head), this); }

   bool empty() const { return count_size == 0; }

   size_t size() const { return count_size; }

   void clear() {
      destroy_tree(root_node);
      root_node = nullptr;
      count_size = 0;
      fix_header();
   }

   pair<iterator, bool> insert(const value_type &value) {
      bool inserted = false;
      root_node = insert_node(root_node, value, inserted, nullptr);
      if (root_node) root_node->parent = head;
      fix_header();
      if (inserted) count_size++;
      Node *x = find_node(root_node, value.first);
      return pair<iterator, bool>(iterator(x, this), inserted);
   }

   void erase(iterator pos) {
      if (!pos.node || pos.node == head || pos.owner != this) throw invalid_iterator();
      root_node = erase_node(root_node, pos.node);
      if (root_node) root_node->parent = head;
      fix_header();
      count_size--;
   }

   size_t count(const Key &key) const {
      return find_node(root_node, key) ? 1 : 0;
   }

   iterator find(const Key &key) {
      Node *x = find_node(root_node, key);
      if (!x) return end();
      return iterator(x, this);
   }

   const_iterator find(const Key &key) const {
      Node *x = find_node(root_node, key);
      if (!x) return cend();
      return const_iterator(const_cast<Node*>(x), this);
   }
};

}

#endif
