// SPDX-License-Identifier: MIT

#pragma once

#include <iosfwd>
#include <span>
#include <string_view>

namespace darm::cli
{
enum class ExitCode : int
{
  success = 0,
  failure = 1,
  usage_error = 2,
};

ExitCode dispatch (std::span<const std::string_view> arguments,
                   std::ostream &output, std::ostream &error);
} // namespace darm::cli
