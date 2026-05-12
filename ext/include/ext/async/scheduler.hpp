#pragma once

#include <coroutine>
#include <queue>

namespace ext::async {

class Scheduler {
 public:
  class ScheduleAwaiter {
   public:
    ScheduleAwaiter(Scheduler& scheduler) : scheduler_(scheduler) {}

    bool await_ready() { return false; }

    void await_resume() {}

    void await_suspend(std::coroutine_handle<> handle) {
      scheduler_.enqueue(handle);
    }

   private:
    Scheduler& scheduler_;
  };

  Scheduler() = default;
  ~Scheduler() = default;

  Scheduler(const Scheduler&) = delete;
  Scheduler& operator=(const Scheduler&) = delete;

  void enqueue(std::coroutine_handle<> handle) { queue_.push(handle); }

  void run() {
    while (!queue_.empty()) {
      auto handle = queue_.front();
      queue_.pop();
      if (!handle.done()) {
        handle.resume();
      }
    }
  }

  void run_once() {
    if (queue_.empty()) {
      return;
    }

    auto handle = queue_.front();
    queue_.pop();
    handle.resume();
  }

  auto schedule() { return ScheduleAwaiter(*this); }

 private:
  std::queue<std::coroutine_handle<>> queue_;
};

}  // namespace ext::async
