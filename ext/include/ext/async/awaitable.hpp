//
// Created by rayesus on 28.02.2026.
//

#pragma once

#include <coroutine>
#include <functional>

namespace ext::async {

class tunable_awaiter {
  bool ready_;

 public:
  explicit(false) tunable_awaiter(bool ready) : ready_{ready} {}
  // Three standard awaiter interface functions:
  bool await_ready() const noexcept { return ready_; }
  static void await_suspend(std::coroutine_handle<>) noexcept {}
  static void await_resume() noexcept {}
};

template <typename Result>
class Awaiter {
 public:
  static bool await_ready() noexcept { return false; }

  template <std::convertible_to<Result> From>
  bool await_suspend(std::coroutine_handle<From> h) {
    result_ = std::make_shared<Result>(h.promise().ctx);
    return false;
  }

  [[nodiscard]] Result& await_resume() const noexcept { return *result_; }

 private:
  std::optional<Result> result_;
};

template <typename Result>
class Promise;

template <typename Result = void>
class Task {
 public:
  using promise_type = Promise<Result>;

  Task(std::coroutine_handle<promise_type> handle) : handle_(handle) {}

  ~Task() { handle_.destroy(); }

  Result& GetValue() { return *handle_.promise().value_; }

  bool IsDone() const noexcept { return handle_.promise().value_.has_value(); }

  bool await_ready() const noexcept { return false; }

  auto await_transform(std::suspend_always) {
    return tunable_awaiter(!handle_.has_value());
  }

  Result await_resume() noexcept { return {}; }

 private:
  std::coroutine_handle<promise_type> handle_;
};

template <>
class Task<void> {
 public:
  using promise_type = Promise<void>;

  Task(std::coroutine_handle<> handle) : handle_(handle) {}

  ~Task() { handle_.destroy(); }

 private:
  std::coroutine_handle<> handle_;
};

template <typename Result>
class Promise {
  friend class Task<Result>;

 public:
  Task<Result> get_return_object() {
    return Task<Result>(std::coroutine_handle<Promise>::from_promise(*this));
  }

  std::suspend_never initial_suspend() noexcept { return {}; }

  std::suspend_always final_suspend() noexcept { return {}; }

  template <std::convertible_to<Result> From>
  void return_value(From&& value) noexcept {
    value_ = std::make_optional<Result>(value);
  }

  void unhandled_exception() {
    std::rethrow_exception(std::current_exception());
  }

 private:
  std::optional<Result> value_;
};

template <>
class Promise<void> {
  Task<void> get_return_object() {
    return Task<void>(std::coroutine_handle<Promise>::from_promise(*this));
  }

  std::suspend_never initial_suspend() noexcept { return {}; }

  std::suspend_always final_suspend() noexcept { return {}; }

  void return_void() noexcept {}

  void unhandled_exception() {
    std::rethrow_exception(std::current_exception());
  }
};

class Awaitable {};

}  // namespace ext::async