#pragma once

#include <atomic>
#include <functional>
#include <thread>

struct HP {
    std::atomic<std::thread::id> id;
    std::atomic<void*> pointer{nullptr};
};

constexpr unsigned MAX_HAZARD_POINTERS = 10;
inline HP hazard_pointers[MAX_HAZARD_POINTERS];

class HP_holder { /* RAII */
    HP* hp{nullptr};

public:
    HP_holder() {
        auto this_id = std::this_thread::get_id();
        for (auto & p: hazard_pointers) {
            auto default_ = std::thread::id();
            if (p.id.compare_exchange_strong(default_, this_id)) {
                hp = &p;
                return;
            }
        }
        throw 42;
    }

    std::atomic<void*>& get_pointer() {
        return hp->pointer;
    }

    ~HP_holder() {
        hp->pointer.store(nullptr);
        hp->id.store(std::thread::id());
    }
};

inline std::atomic<void*>& get_hazard_pointer_for_current_thread() {
    thread_local static HP_holder hazard;
    return hazard.get_pointer();
}

inline bool has_hazard_pointer(void* obj) {
    for (auto& hp : hazard_pointers) {
        if (hp.pointer.load() == obj) {
            return true;
        }
    }
    return false;
}

template <typename T>
inline void do_delete(void* p) {
    delete static_cast<T*>(p);
}

struct ReclaimData {
    void* data;
    std::function<void(void*)> deleter;
    ReclaimData* next{nullptr};

    template <typename T>
    ReclaimData(T* p) : data(p), deleter(&do_delete<T>) {
    }

    ~ReclaimData() {
        deleter(data);
    }
};

inline std::atomic<ReclaimData*> nodes_to_reclaim{nullptr};

inline void add_to_reclaim_list(ReclaimData* node) {
    node->next = nodes_to_reclaim.load();
    while (!nodes_to_reclaim.compare_exchange_weak(node->next, node))
        ;
}

inline void delete_nodes_with_no_hazards() {
    ReclaimData* current = nodes_to_reclaim.exchange(nullptr);
    while (current) {
        ReclaimData* const next = current->next;
        if (!has_hazard_pointer(current->data))
            delete current;
        else
            add_to_reclaim_list(current);
        current = next;
    }
}

template <typename T>
T* Acquire(std::atomic<T*>* ptr) {
    auto& hp = get_hazard_pointer_for_current_thread();
    auto* value = ptr->load();
    do {
        hp.store(value);
        auto* current = ptr->load();
        if (current == value) {
            return current;
        }
        value = current;
    } while (true);
}

inline void Release() {
    get_hazard_pointer_for_current_thread().store(nullptr);
}

inline void Retire(ReclaimData* entry) {
    if (entry->data && has_hazard_pointer(entry->data)) {
        /*
            ощущение лажи в этом месте как обычно не подвело - список на удаление нужен;
            try find out why
        */
        add_to_reclaim_list(entry);
    } else {
        delete entry;
    }
    delete_nodes_with_no_hazards();
}
