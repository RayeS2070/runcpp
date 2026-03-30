#include <poland_ext.hpp>

#include <utility>

namespace tasks::pext {

std::string ParseExt(std::string_view data) {
  std::ignore = data;
  return std::string();
}

std::int64_t Execute(std::string_view data) {
  std::ignore = data;
  return {};
}

}  // namespace tasks::pext
