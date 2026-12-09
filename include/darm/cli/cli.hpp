// SPDX-License-Identifier: MIT

#ifndef DARM_CLI_CLI_HPP
#define DARM_CLI_CLI_HPP

#include <cstdint>
#include <iosfwd>
#include <span>
#include <string_view>

namespace darm::cli
{
enum class ExitCode : std::uint8_t
{
  success = 0,
  failure = 1,
  usage_error = 2,
};

ExitCode dispatch (std::span<const std::string_view> arguments,
                   std::ostream &output, std::ostream &error);
} // namespace darm::cli

#endif // DARM_CLI_CLI_HPP
