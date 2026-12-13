#pragma once

#include <atomic>
#include <stack>
#include <optional>
#include <utility>

template <class T>
class MPSCStack {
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
    // Not safe to call concurrently.
    std::optional<T> Pop() {
        auto old_head = head_.load();

        if (!old_head) {
            return std::nullopt;
        }

        while (!head_.compare_exchange_weak(old_head, old_head->next)) {
        }

        auto obj = std::move(old_head->value);
        delete old_head;
        return obj;
    }

    ~MPSCStack() {
        auto* head = head_.exchange(nullptr);
        while (head) {
            delete std::exchange(head, head->next);
        }
    }

private:
    struct Node {
        T value;
        Node* next;
    };

    std::atomic<Node*> head_ = nullptr;
};
