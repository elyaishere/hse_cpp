#pragma once

#include "hp.h"

#include <atomic>
#include <memory>
#include <optional>
#include <utility>

template <class T>
class MPMCStack {
public:
    // Push adds one element to stack top.
    // Safe to call from multiple threads.
    void Push(T value) {
        auto old_head = head_.load();
        auto new_head = new Node{std::move(value), old_head};
        while (!head_.compare_exchange_weak(new_head->next, new_head)) {
        }
    }

    // Pop removes top element from the stack.
    // Safe to call concurrently.
    std::optional<T> Pop() {
        if (!head_.load()) {
            delete_nodes_with_no_hazards();
            return std::nullopt;
        }

        std::unique_ptr<ReclaimData, decltype(&Retire)> reclaim(new ReclaimData(static_cast<Node*>(nullptr)), &Retire);
        Node* head;
        while ((head = Acquire(&head_)) && !head_.compare_exchange_weak(head, head->next)) {
        }
        if (!head) {
            return std::nullopt;
        }

        reclaim->data = head;
        Release();
        return std::move(head->value);
    }

    ~MPMCStack() {
        auto* head = head_.exchange(nullptr);
        while (head) {
            auto* node = std::exchange(head, head->next);
            delete node;
        }
        delete_nodes_with_no_hazards();
    }

private:
    struct Node {
        T value;
        Node* next;
    };

    std::atomic<Node*> head_ = nullptr;
};

