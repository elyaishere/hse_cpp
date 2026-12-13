#include <iostream>
#include <memory>


int main() {
    std::atomic<std::shared_ptr<int>> p;
    std::cout << p.is_lock_free() << std::endl;
}
