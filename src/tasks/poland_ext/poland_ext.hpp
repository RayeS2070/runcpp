#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace tasks::pext {

std::string ParseExt(std::string_view data);

std::int64_t Execute(std::string_view data);

}  // namespace tasks::pext
