#include <algorithm>
#include <charconv>
#include <cstddef>
#include <execution>
#include <map>
#include <new>
#include <print>
#include <queue>
#include <ranges>
#include <stdexcept>
#include <thread>
#include <variant>

#include <boost/asio/io_context.hpp>
#include <boost/fiber/all.hpp>

#include <fmt/base.h>
#include <fmt/chrono.h>
#include <fmt/format.h>
#include <fmt/ranges.h>
#include <fmt/std.h>

#include <spdlog/spdlog.h>

#include <QApplication>
#include <QLabel>
#include <QLayout>
#include <QWindow>

#include <scn/chrono.h>
#include <scn/ranges.h>
#include <scn/scan.h>

#include <stdexec/coroutine.hpp>
#include <stdexec/execution.hpp>

#include <kelcoro/kelcoro.hpp>

#include <ext/async/awaitable.hpp>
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

// Пул потоков на базе std::thread
class ThreadPool {
 public:
  explicit ThreadPool(size_t n) : mIsDone(false) {
    // Создаем n рабочих потоков
    for (size_t i = 0; i < n; ++i) {
      mWorkers.emplace_back([this] { Worker(); });
    }
  }

  ~ThreadPool() {
    // Сигнализируем потокам завершиться и пробуждаем их
    mIsDone = true;
    mCv.notify_all();
    // Явно ждем завершения всех std::thread
    for (auto &t : mWorkers) {
      if (t.joinable()) {
        t.join();
      }
    }

    // Уничтожаем оставшиеся корутины в очереди, чтобы избежать утечек
    std::scoped_lock lock(mMutex);
    while (!mTasks.empty()) {
      mTasks.front().destroy();
      mTasks.pop();
    }
  }

  // Добавить корутину в очередь
  void Schedule(std::coroutine_handle<> h) {
    {
      std::scoped_lock lock(mMutex);
      mTasks.push(h);
    }
    mCv.notify_one();
  }

  operator bool() const noexcept { return !mTasks.empty(); }

 private:
  void Worker() {
    while (!mIsDone) {
      std::coroutine_handle<> h;
      {
        std::unique_lock<std::mutex> lock(mMutex);
        mCv.wait(lock, [&] { return mIsDone || !mTasks.empty(); });
        if (mIsDone && mTasks.empty())
          return;  // выходим, когда завершили все задачи
        h = mTasks.front();
        mTasks.pop();
      }
      h.resume();  // возобновляем корутину
    }
  }

  std::vector<std::thread> mWorkers;           // рабочие потоки
  std::queue<std::coroutine_handle<>> mTasks;  // очередь корутин
  std::mutex mMutex;                           // защитный мьютекс
  std::condition_variable mCv;                 // условная переменная
  std::atomic<bool> mIsDone;                   // флаг завершения
};

// Awaiter для планирования на пул
struct ScheduleOnPool {
  ThreadPool &mPool;

  bool await_ready() const noexcept { return false; }
  void await_suspend(std::coroutine_handle<> h) noexcept {
    mPool.Schedule(h);  // ставим в очередь
  }
  void await_resume() noexcept {}
};

using Foo = std::tuple<std::int32_t, std::string>;

using Foos = std::vector<Foo>;

}  // namespace

/*
auto main([[maybe_unused]] int argc, [[maybe_unused]] char *argv[]) -> int {
  using namespace std::string_view_literals;

  Foos foos{};

  auto range = foos | std::views::elements<0>;
}
*/

struct Env {
  using mutex = boost::fibers::mutex;
  using condition_variable_any = boost::fibers::condition_variable_any;
  using thread = std::thread;

  condition_variable_any cv_;
  mutex mtx_;
  thread worker_;

  explicit Env() {
    using boost::fibers::use_scheduling_algorithm;
    using boost::fibers::algo::work_stealing;

    worker_ = thread([this]() {
      use_scheduling_algorithm<work_stealing>(2);
      mtx_.lock();
      cv_.wait(mtx_);
      mtx_.unlock();
    });
    use_scheduling_algorithm<work_stealing>(2);
  }

  ~Env() {
    cv_.notify_all();
    worker_.join();
  }
};

auto &GetFibers() {
  static std::vector<boost::fibers::fiber> fibers;
  return fibers;
}

auto &GetEnvironment() {
  static Env env;
  return env;
}

void fiber_func(int id) {
  std::println("fiber id = {}, thread id = {}", id, std::this_thread::get_id());
}

// int main() {
//   std::ignore = GetFibers();
//   auto &env = GetEnvironment();
//   for (int i = 1; i <= 3; ++i) {
//     GetFibers().emplace_back(fiber_func, i);
//   }
//   for (auto &f : GetFibers()) {
//     f.join();
//   }
//   return 0;
// }

int main(int argc, char *argv[]) {
  std::ignore = ext::try_invoke([] { throw 1; });

  QApplication app(argc, argv);

  QWidget window;
  window.resize(320, 240);
  window.show();
  window.setWindowTitle(
      QApplication::translate("toplevel", "Top-level widget"));

  return app.exec();
}