#include <coroutine>
#include <iostream>

struct resumable_thing {
  struct promise_type {
    resumable_thing get_return_object() {
      return resumable_thing(
          std::coroutine_handle<promise_type>::from_promise(*this));
    }
    auto initial_suspend() { return std::suspend_never(); }
    void return_void() {}
    void unhandled_exception() { std::terminate(); }
    auto final_suspend() noexcept { return std::suspend_always(); }
  };

  void resume() {
    if (handle && !handle.done())
      handle.resume();
  }
  ~resumable_thing() {
    if (handle) {
      handle.destroy();
      handle = nullptr;
    }
  }

  explicit resumable_thing(std::coroutine_handle<promise_type> handle)
      : handle(handle) {}

  std::coroutine_handle<promise_type> handle{};
};

resumable_thing counter() {
  /*
      __counter_ctx * __ctx = new __counter_ctx{};
      auto&& return_obj = __ctx->promise.get_return_object();

      try {
          co_await __ctx->promise.initial_suspend();
  */
  std::cout << "counter: called\n";
  for (unsigned i = 1;; ++i) {
    co_await std::suspend_always{}; /*
        auto&& awaiter = std::suspend_always{};
        if (!awaiter.await_ready()) {
            // suspension
            awaiter.await_suspend(coroutine_handle);
                // return to caller
            // RP
        }
        auto result = awaiter.await_resume();
    */
    std::cout << "counter: resumed (#" << i << ")\n";
  }

  /*
      __ctx->promise.return_void();
      goto final_suspend;
  */
  /*
      } catch (...) {
       if (initial failed) throw;
          __ctx->promise.unhandled_exceptions();
      }

  final_suspend:
      co_await __ctx->promise.final_suspend();
      delete __ctx;
  */
}

int main() {
  std::cout << "main: calling counter\n";
  auto the_counter = counter();
  std::cout << "main: resuming counter\n";
  the_counter.resume();
  the_counter.resume();
  std::cout << "main: done\n";
}
