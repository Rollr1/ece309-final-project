#include "memory/memory_index.h"

#include <utility>

MemoryIndex::~MemoryIndex() { clear(); }

bool MemoryIndex::insert(MemoryRecord rec) {
    Node** place = &root_;
    while (*place != nullptr) {
        if (rec.id == (*place)->rec.id) return false;
        if (rec.id < (*place)->rec.id) place = &(*place)->left;
        else place = &(*place)->right;
    }

    *place = new Node{std::move(rec), nullptr, nullptr};
    ++count_;
    return true;
}

const MemoryRecord* MemoryIndex::find(std::uint64_t id) const {
    const Node* current = root_;
    while (current != nullptr) {
        if (id == current->rec.id) return &current->rec;
        if (id < current->rec.id) current = current->left;
        else current = current->right;
    }
    return nullptr;
}

bool MemoryIndex::remove(std::uint64_t id) {
    Node** place = &root_;
    while (*place != nullptr && (*place)->rec.id != id) {
        if (id < (*place)->rec.id) place = &(*place)->left;
        else place = &(*place)->right;
    }
    if (*place == nullptr) return false;

    Node* target = *place;
    if (target->left != nullptr && target->right != nullptr) {
        // copy the next id over, then unlink that next node from its old spot
        Node** next = &target->right;
        while ((*next)->left != nullptr) next = &(*next)->left;
        target->rec = std::move((*next)->rec);
        Node* old_next = *next;
        *next = old_next->right;
        delete old_next;
    } else {
        *place = target->left != nullptr ? target->left : target->right;
        delete target;
    }
    --count_;
    return true;
}

std::size_t MemoryIndex::size() const noexcept { return count_; }

std::size_t MemoryIndex::height() const { return height_of(root_); }

std::size_t MemoryIndex::height_of(const Node* node) {
    if (node == nullptr) return 0;
    const std::size_t left_height = height_of(node->left);
    const std::size_t right_height = height_of(node->right);
    return 1 + (left_height > right_height ? left_height : right_height);
}

void MemoryIndex::in_order(
    const Node* node, const std::function<void(const MemoryRecord&)>& fn) {
    if (node == nullptr) return;
    in_order(node->left, fn);
    fn(node->rec);
    in_order(node->right, fn);
}

void MemoryIndex::for_each_in_order(
    const std::function<void(const MemoryRecord&)>& fn) const {
    in_order(root_, fn);
}

void MemoryIndex::destroy(Node* node) {
    if (node == nullptr) return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void MemoryIndex::clear() {
    destroy(root_);
    root_ = nullptr;
    count_ = 0;
}
