#pragma once

#include <chrono>
#include <cpuid.h>
#include <cstdint>
#include <iostream>
#include <optional>
#include <system_error>
#include <x86intrin.h>

namespace NTime {
using TCpuTime = uint64_t;
using TCpuDuration = uint64_t;

__attribute__((always_inline)) inline uint64_t CycleCount() noexcept {
  unsigned hi, lo;
  __asm__ __volatile__("rdtscp" : "=a"(lo), "=d"(hi)::"%rcx");

  return ((unsigned long long)lo) | (((unsigned long long)hi) << 32);
}

__attribute__((always_inline)) inline TCpuTime Now() { return CycleCount(); }

bool IsSaneTicksPerSecond(double ticksPerSecond) {
  return ticksPerSecond >= 5e8 && ticksPerSecond <= 1e10;
}

std::optional<double> TryGetTicksPerSecondFromCpuid() {
  uint32_t eax, ebx, ecx, edx;
  // Zero eax/ebx/ecx means "not enumerated".
  if (!__get_cpuid(0x15, &eax, &ebx, &ecx, &edx) || eax == 0 || ebx == 0 ||
      ecx == 0) {
    return std::nullopt;
  }
  return static_cast<double>(ecx) * ebx / eax;
}

double ComputeTicksPerSecond() {
  uint32_t eax, ebx, ecx, edx;
  if (!__get_cpuid(0x80000007, &eax, &ebx, &ecx, &edx) || !(edx & (1u << 8))) {
    std::cerr << "could not get cpuid\n";
    std::exit(EXIT_FAILURE);
  }

  auto filterSane = [](std::optional<double> ticksPerSecond) {
    return ticksPerSecond && IsSaneTicksPerSecond(*ticksPerSecond)
               ? ticksPerSecond
               : std::nullopt;
  };

  auto ticksPerSecond = filterSane(TryGetTicksPerSecondFromCpuid());

  if (!ticksPerSecond) {
    std::cerr << "could not get ticks per second\n";
    std::exit(EXIT_FAILURE);
  }

  return *ticksPerSecond;
}

double GetMicrosecondsToTicks() {
  static const auto MicrosecondsToTicks = ComputeTicksPerSecond() / 1'000'000;
  return MicrosecondsToTicks;
}

double GetTicksToMicroseconds() {
  static const auto TicksToMicroseconds = 1.0 / GetMicrosecondsToTicks();
  return TicksToMicroseconds;
}

std::chrono::microseconds CpuDurationToDuration(TCpuDuration cpuDuration) {
  return std::chrono::microseconds(
      static_cast<uint64_t>(cpuDuration * GetTicksToMicroseconds()));
}
} // namespace NTime
