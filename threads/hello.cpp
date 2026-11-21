#include <chrono>
#include <fstream>
#include <iostream>
#include <mutex>
#include <thread>

int main() {
  using namespace std::chrono_literals;
  std::thread t;
  // путь потока
  // https://github.com/gcc-mirror/gcc/blob/master/libstdc%2B%2B-v3/src/c%2B%2B11/thread.cc#L162
  // https://github.com/gcc-mirror/gcc/blob/master/libgcc/gthr-posix.h#L706
  // https://elixir.bootlin.com/glibc/glibc-2.44.9000/source/nptl/pthread_create.c#L649
  // https://elixir.bootlin.com/glibc/glibc-2.44.9000/source/nptl/pthread_create.c#L234
  // https://elixir.bootlin.com/glibc/glibc-2.44.9000/source/sysdeps/unix/sysv/linux/alpha/clone.S#L40

  // https://elixir.bootlin.com/glibc/glibc-2.44.9000/source/sysdeps/unix/sysv/linux/arch-fork.h#L35

  int32_t value = 0;
  std::mutex m; // mutual exclusion
  std::thread tmp{[&] {
    std::unique_lock lk{m};
    value = 42;
    lk.unlock();
    // dooo
    lk.lock();
    value = 100;
  }};
  m.lock();
  std::cout << value << std::endl;
  m.unlock();
  tmp.join(); // detach

  // pthread_exit(nullptr);
  // strace
}
