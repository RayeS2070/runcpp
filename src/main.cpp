#include <algorithm>
#include <charconv>
#include <cstddef>
#include <execution>
#include <inplace_vector>
#include <map>
#include <memory>
#include <meta>
#include <new>
#include <print>
#include <queue>
#include <ranges>
#include <stdexcept>
#include <thread>
#include <unordered_map>
#include <valarray>
#include <variant>
#include <vector>

#include <boost/asio/io_context.hpp>
#include <boost/fiber/all.hpp>

#include <fmt/base.h>
#include <fmt/chrono.h>
#include <fmt/format.h>
#include <fmt/ranges.h>
#include <fmt/std.h>

#include <llvm/Support/raw_ostream.h>
#include <spdlog/spdlog.h>

// #include <QApplication>
// #include <QLabel>
// #include <QLayout>
// #include <QWindow>

#include <scn/chrono.h>
#include <scn/ranges.h>
#include <scn/scan.h>

#include <stdexec/coroutine.hpp>
#include <stdexec/execution.hpp>

#include <kelcoro/kelcoro.hpp>

#include <ext/async/awaitable.hpp>
#include <ext/async/scheduler.hpp>
#include <ext/stackfull_exception.hpp>
#include <ext/try_invoke.hpp>

template <>
struct fmt::formatter<boost::stacktrace::stacktrace> : formatter<string_view> {
  auto format(const boost::stacktrace::stacktrace &stacktrace,
              format_context &ctx) const -> format_context::iterator {
    return fmt::format_to(ctx.out(), "{}", to_string(stacktrace));
  }
};

namespace {
template <typename Functor, typename... Args>
auto curry(Functor &&functor, Args &&...args) {
  return [functor = std::forward<Functor>(functor),
          tuple = std::make_tuple(std::forward<Args>(
              args)...)]<typename... NextArgs>(NextArgs &&...next_args) {
    return [&]<size_t... Ids>(std::index_sequence<Ids...>) {
      return std::invoke(functor,
                         std::forward_like<Args>(std::get<Ids>(tuple))...,
                         std::forward<NextArgs>(next_args)...);
    }(std::make_index_sequence<sizeof...(Args)>());
  };
}

struct Task {
  struct promise_type {
    Task get_return_object() { return Task{Handle::from_promise(*this)}; }
    std::suspend_never initial_suspend() { return {}; }
    std::suspend_never final_suspend() noexcept {
      if (nextTask) {
        nextTask->resume();
      }
      return {};
    }
    void return_void() {}
    void unhandled_exception() {}
    std::optional<std::coroutine_handle<promise_type>> nextTask;
  };

  using Handle = std::coroutine_handle<promise_type>;
  Handle coroutine;

  struct Awaiter {
    Task &task;

    bool await_ready() const noexcept { return false; }
    void await_suspend(std::coroutine_handle<promise_type> h) noexcept {
      task.coroutine.promise().nextTask = h;
    }
    void await_resume() const noexcept {}
  };

  Awaiter operator co_await() noexcept { return Awaiter{*this}; }
};

using subscription_id_t = std::uint32_t;

class Brocker {
 public:
  class SubscribeHandler {
   public:
    SubscribeHandler() = default;

    SubscribeHandler(Brocker &brocker, subscription_id_t sid)
        : brocker_(&brocker), sid_(sid) {
      std::println("SubscribeHandler");
    }

    ~SubscribeHandler() {
      if (brocker_) brocker_->Unsubscribe(sid_);
      std::println("~SubscribeHandler");
    }

    SubscribeHandler(const SubscribeHandler &) = delete;
    SubscribeHandler &operator=(const SubscribeHandler &) = delete;

    SubscribeHandler(SubscribeHandler &&other) noexcept
        : brocker_(std::exchange(other.brocker_, nullptr)),
          sid_(std::exchange(other.sid_, 0u)) {
      if (brocker_) {
        brocker_->ChangeDeactivation(
            sid_, std::bind_front(&SubscribeHandler::Deactivate, this));
      }
    }

    SubscribeHandler &operator=(SubscribeHandler &&other) noexcept {
      brocker_ = std::exchange(other.brocker_, nullptr);
      sid_ = std::exchange(other.sid_, 0u);

      if (brocker_) {
        brocker_->ChangeDeactivation(
            sid_, std::bind_front(&SubscribeHandler::Deactivate, this));
      }

      return *this;
    }

    subscription_id_t GetId() const { return sid_; }

    void Deactivate() { brocker_ = nullptr; }

   private:
    Brocker *brocker_ = nullptr;
    subscription_id_t sid_ = 0u;
  };

  using Subscription = std::function<void(std::string)>;
  using HandleDeactivation = std::function<void()>;

  struct SubscribeController {
    Subscription subscription;
    HandleDeactivation deactivation;
  };

  Brocker() { std::println("Brocker"); }

  ~Brocker() {
    for (auto &[_, deactivation] : map_ | std::views::values) deactivation();
    std::println("~Brocker");
  }

  [[nodiscard]] SubscribeHandler Sunscribe(
      std::function<void(std::string)> callback) {
    auto sid = ++counter_;
    SubscribeHandler handler(*this, sid);
    std::ignore = map_.emplace(
        sid, SubscribeController{.subscription = callback,
                                 .deactivation = std::bind_front(
                                     &SubscribeHandler::Deactivate, &handler)});
    std::println("Subscribed");

    return handler;
  }

  void Send(subscription_id_t sid, std::string data) {
    if (auto it = map_.find(sid); it != map_.end())
      it->second.subscription(std::move(data));
  }

  void SendAll(std::string data) {
    std::println("Send to all");
    for (auto &&[_, controller] : map_) controller.subscription(data);
  }

 private:
  void Unsubscribe(subscription_id_t sid) {
    std::println("Unsubscribed");
    map_.erase(sid);
  }

  void ChangeDeactivation(subscription_id_t sid,
                          std::function<void()> deactivation) {
    if (auto it = map_.find(sid); it != map_.end()) {
      it->second.deactivation = deactivation;
      std::println("Deactivation func changed");
    }
  }

  subscription_id_t counter_{0u};
  std::unordered_map<subscription_id_t, SubscribeController> map_;
};

using SubscribeHandler = Brocker::SubscribeHandler;

}  // namespace

auto main([[maybe_unused]] int argc, [[maybe_unused]] char *argv[]) -> int {
  using namespace std::string_view_literals;

  return 0;
}
