#pragma once

#include <exception>
#include <expected>
#include <format>
#include <string>
#include <string_view>
#include <type_traits>

#include <ext/stackfull_exception.hpp>
#include <boost/stacktrace.hpp>

template <>
struct std::formatter<boost::stacktrace::stacktrace> : formatter<string_view> {
  auto format(const boost::stacktrace::stacktrace &stacktrace,
              format_context &ctx) const -> format_context::iterator {
    return std::format_to(ctx.out(), "{}", to_string(stacktrace));
  }
};  // namespace std

namespace ext {

class ExceptionInfo {
 public:
  ExceptionInfo(std::string_view what, std::string_view where)
      : what_(what), where_(where) {}

  std::string_view what() const { return what_; }

  std::string_view where() const { return where_; }

 private:
  std::string what_;
  std::string where_;
};

template <typename T>
using SomeName = std::expected<T, ExceptionInfo>;

template <typename Fn, typename... Args>
auto try_invoke(Fn &&fn, Args &&...args)
    -> std::expected<std::invoke_result_t<Fn, Args...>, ExceptionInfo>
  requires(!std::same_as<std::invoke_result_t<Fn, Args...>, void>)
{
  using namespace std::string_view_literals;

  try {
    return std::invoke(std::forward<Fn>(fn), std::forward<Args>(args)...);
  } catch (const StackfullException &sfe) {
    return std::unexpected(
        ExceptionInfo(sfe.What(), std::format("{}", sfe.Where())));
  } catch (const std::exception &e) {
    auto stacktrace = boost::stacktrace::stacktrace::from_current_exception();
    return std::unexpected(
        ExceptionInfo(e.what(), std::format("{}", stacktrace)));
  } catch (...) {
    constexpr auto kUnknownException = "unknown exception"sv;
    auto stacktrace = boost::stacktrace::stacktrace::from_current_exception();
    return std::unexpected(
        ExceptionInfo(kUnknownException, std::format("{}", stacktrace)));
  }
}

struct success {};

template <typename Fn, typename... Args>
auto try_invoke(Fn &&fn, Args &&...args)
    -> std::expected<success, ExceptionInfo>
  requires(std::same_as<std::invoke_result_t<Fn, Args...>, void>)
{
  using namespace std::string_view_literals;

  try {
    std::invoke(std::forward<Fn>(fn), std::forward<Args>(args)...);
    return success{};
  } catch (const StackfullException &sfe) {
    return std::unexpected(
        ExceptionInfo(sfe.What(), std::format("{}", sfe.Where())));
  } catch (const std::exception &e) {
    auto stacktrace = boost::stacktrace::stacktrace::from_current_exception();
    return std::unexpected(
        ExceptionInfo(e.what(), std::format("{}", stacktrace)));
  } catch (...) {
    constexpr auto kUnknownException = "unknown exception"sv;
    auto stacktrace = boost::stacktrace::stacktrace::from_current_exception();
    return std::unexpected(
        ExceptionInfo(kUnknownException, std::format("{}", stacktrace)));
  }
}

}  // namespace ext