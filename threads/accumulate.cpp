#include "timer.h"

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <iterator>
#include <numeric>
#include <sched.h>
#include <thread>
#include <utility>
#include <vector>

namespace {
std::vector<int> get_cpus() {
  cpu_set_t cpu_set;
  if (sched_getaffinity(0, sizeof(cpu_set), &cpu_set)) {
    std::cerr << "failed get cpu affinity\n";
    std::exit(EXIT_FAILURE);
  }

  std::vector<int> cpus;
  for (int cpu = 0; cpu < CPU_SETSIZE; ++cpu) {
    if (CPU_ISSET(cpu, &cpu_set)) {
      cpus.push_back(cpu);
    }
  }
  return cpus;
}

void pin_to_cpu(int cpu) {
  cpu_set_t cpu_set;
  CPU_ZERO(&cpu_set);
  CPU_SET(cpu, &cpu_set);
  if (sched_setaffinity(0, sizeof(cpu_set), &cpu_set) == -1) {
    std::cerr << "could not pin to CPU " << cpu << '\n';
    std::exit(EXIT_FAILURE);
  }
}

uint64_t median(std::vector<uint64_t> values) {
  assert(!values.empty());

  const auto middle = values.begin() + values.size() / 2;
  std::nth_element(values.begin(), middle, values.end());
  if (values.size() % 2 != 0) {
    return *middle;
  }

  const auto lower = *std::max_element(values.begin(), middle);
  return lower + (*middle - lower) / 2;
}

template <typename Iterator, typename T>
T parallel_accumulate(Iterator first, Iterator last, T init,
                      size_t thread_count, const std::vector<int> &cpus) {
  const auto length = std::distance(first, last);
  if (length == 0) {
    return init;
  }

  thread_count = std::min(thread_count, static_cast<size_t>(length));
  const auto block_size =
      (static_cast<size_t>(length) + thread_count - 1) / thread_count;

  std::vector<T> partial_results(thread_count);
  std::vector<std::thread> workers;
  workers.reserve(thread_count);

  auto block_begin = first;
  for (size_t i = 0; i < thread_count; ++i) {
    const auto remaining = std::distance(block_begin, last);
    const auto current_block_size =
        std::min(static_cast<size_t>(remaining), block_size);
    auto block_end = std::next(block_begin, current_block_size);
    const int cpu = cpus[i % cpus.size()];

    workers.emplace_back(
        [block_begin, block_end, &partial_results, i, cpu] mutable {
          pin_to_cpu(cpu);
          // for (; block_begin != block_end; ) {
          //     partial_results[i] += *(block_begin++);
          // }
          partial_results[i] = std::accumulate(block_begin, block_end, T{});
        });
    block_begin = block_end;
  }

  for (auto &worker : workers) {
    worker.join();
  }

  return std::accumulate(partial_results.begin(), partial_results.end(), init);
}
} // namespace

int main(int argc, char** argv) {

  const auto cpus = get_cpus();
  if (cpus.empty()) {
    std::cerr << "no CPUs available\n";
    return EXIT_FAILURE;
  }

  constexpr size_t number_count = 10'000'000;
  constexpr int trials = 9;
  const size_t thread_count = std::stoi(argv[1]); //std::min(cpus.size(), number_count);

  std::vector<uint64_t> numbers(number_count);
  std::iota(numbers.begin(), numbers.end(), uint64_t{1});

  const auto sequential_start = NTime::Now();
  const auto expected =
      std::accumulate(numbers.begin(), numbers.end(), uint64_t{0});
  const auto sequential_end = NTime::Now();
  const auto sequential_ticks = sequential_end - sequential_start;

  const auto warmup_result = parallel_accumulate(
      numbers.begin(), numbers.end(), uint64_t{0}, thread_count, cpus);
  if (warmup_result != expected) {
    std::cerr << "wrong result: " << warmup_result << ", expected: " << expected
              << '\n';
    return EXIT_FAILURE;
  }

  std::vector<uint64_t> durations;
  durations.reserve(trials);
  for (int trial = 0; trial < trials; ++trial) {
    const auto start = NTime::Now();
    const auto result = parallel_accumulate(numbers.begin(), numbers.end(),
                                            uint64_t{0}, thread_count, cpus);
    const auto end = NTime::Now();

    if (result != expected) {
      std::cerr << "wrong result: " << result << ", expected: " << expected
                << '\n';
      return EXIT_FAILURE;
    }
    durations.push_back(end - start);
  }

  const auto elapsed_ticks = median(std::move(durations));
  const auto elapsed = NTime::CpuDurationToDuration(elapsed_ticks);
  const auto sequential_elapsed =
      NTime::CpuDurationToDuration(sequential_ticks);
  const auto speedup = static_cast<double>(sequential_ticks) / elapsed_ticks;
  std::cout << "elements: " << number_count << '\n'
            << "threads: " << thread_count << '\n'
            << "sequential accumulate: " << sequential_elapsed.count()
            << " us\n"
            << "parallel accumulate median: " << elapsed.count() << " us\n"
            << "speedup: " << speedup << "x\n"
            << "result: " << expected << '\n';
}
