#include <memory>
#include <mutex>
#include <thread>
#include <chrono>
#include <atomic>

struct Resource {
    void do_something() {}
};

std::shared_ptr<Resource> resource_ptr;
std::mutex mtx;
std::atomic<int> c;
void foo() {
    {
        std::lock_guard lock(mtx);
        if (!resource_ptr) {
            resource_ptr.reset(new Resource);
        }
    }
    // if (!resource_ptr) { // 1
    //     std::lock_guard lock(mtx);
    //     if (!resource_ptr) {
    //         resource_ptr.reset(new Resource); // 2
    //     }
    // }
    resource_ptr->do_something();
}

int main() {
    using namespace std::chrono_literals;
    for (int i = 0; i < 10; ++i) {
        std::jthread {[i] {
            std::this_thread::sleep_for(std::chrono::seconds(i % 2));
            foo();
            ++c;
        }}.detach();
    }
    while (c != 9) {

    }
}
