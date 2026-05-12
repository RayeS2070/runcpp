//
// Created by rayesus on 28.02.2026.
//

#pragma once

#include <coroutine>
#include <functional>

namespace ext::async {

// Awaiter для простого контроля выполнения
class tunable_awaiter {
  bool ready_;

 public:
  explicit tunable_awaiter(bool ready) : ready_{ready} {}

  bool await_ready() const noexcept { return ready_; }
  static void await_suspend(std::coroutine_handle<>) noexcept {}
  static void await_resume() noexcept {}
};

template <typename>
class Task;

template <typename Result = void>
class Task {
 public:
  class Promise {
   public:
    Task get_return_object() {
      return Task(std::coroutine_handle<Promise>::from_promise(*this));
    }

    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_always final_suspend() noexcept { return {}; }

    template <std::convertible_to<Result> From>
    void return_value(From&& value) noexcept {
      value_ = std::make_optional<Result>(std::forward<From>(value));
    }

    void unhandled_exception() {
      std::rethrow_exception(std::current_exception());
    }

   private:
    std::optional<Result> value_;
  };

  using promise_type = Promise;

  explicit Task(std::coroutine_handle<promise_type> handle) : handle_(handle) {}

  ~Task() {
    if (handle_) {
      handle_.destroy();
    }
  }

  // Запрещаем копирование - корутины не копируются
  Task(const Task&) = delete;
  Task& operator=(const Task&) = delete;

  // Разрешаем перемещение
  Task(Task&& other) noexcept
      : handle_(std::exchange(other.handle_, nullptr)) {}

  Task& operator=(Task&& other) noexcept {
    if (this != &other) {
      if (handle_) {
        handle_.destroy();
      }
      handle_ = std::exchange(other.handle_, nullptr);
    }
    return *this;
  }

  // Проверка завершения
  bool IsDone() const noexcept { return handle_ && handle_.done(); }

  // Получение результата
  Result& GetValue() { return handle_.promise().value_.value(); }

  // awaiter interface
  bool await_ready() const noexcept { return IsDone(); }

  void await_suspend(std::coroutine_handle<> h) const {
    if (handle_ && !handle_.done()) {
      handle_.suspend();
    }
  }

  Result await_resume() { return handle_.promise().value_.value(); }

 private:
  std::coroutine_handle<promise_type> handle_;
};

template <>
class Task<void> {
 public:
  class Promise {
   public:
    Task get_return_object() {
      return Task(std::coroutine_handle<Promise>::from_promise(*this));
    }

    std::suspend_never initial_suspend() noexcept { return {}; }
    std::suspend_always final_suspend() noexcept { return {}; }

    void return_void() noexcept {}

    void unhandled_exception() {
      std::rethrow_exception(std::current_exception());
    }
  };

  using promise_type = Promise;

  explicit Task(std::coroutine_handle<promise_type> handle) : handle_(handle) {}

  ~Task() {
    if (handle_) {
      handle_.destroy();
    }
  }

  Task(const Task&) = delete;
  Task& operator=(const Task&) = delete;

  Task(Task&& other) noexcept
      : handle_(std::exchange(other.handle_, nullptr)) {}

  Task& operator=(Task&& other) noexcept {
    if (this != &other) {
      if (handle_) {
        handle_.destroy();
      }
      handle_ = std::exchange(other.handle_, nullptr);
    }
    return *this;
  }

  bool IsDone() const noexcept { return handle_ && handle_.done(); }

  bool await_ready() const noexcept { return IsDone(); }

  void await_resume() {}

 private:
  std::coroutine_handle<promise_type> handle_;
};

}  // namespace ext::async