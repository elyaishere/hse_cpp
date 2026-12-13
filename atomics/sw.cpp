#include <vector>
#include <atomic>
#include <chrono>
#include <thread>
#include <iostream>

std::vector<int> data;
std::atomic_flag data_ready;

void reader_thread() {
    using namespace std::chrono_literals;
    while(!data_ready.test() /* 1 */ ) {
        std::this_thread::sleep_for(1ms);
    }
    std::cout << "Data is ready: " << data[0] /* 2 */ << std::endl;
}

void writer_thread() {
    data.push_back(42);        /* 3 */
    data_ready.test_and_set(); /* 4 */
}
/* seq_cst */
std::atomic<bool> x = {false}, y = {false};
std::atomic<int> z = {0};

void read_x_then_y() {
    while (!x.load(std::memory_order_seq_cst));
    if (y.load(std::memory_order_seq_cst) /* 3 */ ) ++z;
}

void read_y_then_x() {
    while (!y.load(std::memory_order_seq_cst));
    if (x.load(std::memory_order_seq_cst) /* 4 */ ) ++z;
}

// std::thread a([] { x.store(true, std::memory_order_seq_cst) /* 1 */ ; });
// std::thread b([] { y.store(true, std::memory_order_seq_cst) /* 2 */ ; });
// std::thread c(read_x_then_y);
// std::thread d(read_y_then_x);
// a.join(); b.join(); c.join(); d.join();
// assert(z.load() != 0);

/* relaxed */
void write_x_then_y() {
    x.store(true, std::memory_order_relaxed) /* 1 */;
    y.store(true, std::memory_order_relaxed) /* 2 */;
}

void read_y_then_x() {
    while(!y.load(std::memory_order_relaxed) /* 3 */ );
    if(x.load(std::memory_order_relaxed) /* 4 */ ) ++z;
}

// std::thread a(write_x_then_y);
// std::thread b(read_y_then_x);
// a.join(); b.join();
// assert(z.load() != 0);

/* acq-rel */
// relaxed?, seq_cst?

// https://elixir.bootlin.com/glibc/glibc-2.43.9000/source/sysdeps/mach/hurd/htl/bits/types/struct___pthread_mutex.h#L25
// https://elixir.bootlin.com/glibc/glibc-2.43.9000/source/mach/lowlevellock.h#L74

// https://travisdowns.github.io/blog/2020/07/06/concurrency-costs.html
