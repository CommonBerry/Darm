// SPDX-License-Identifier: MIT

#include <darm/cli/cli.hpp>

#include <cstddef>
#include <iostream>
#include <string_view>
#include <vector>

int
main (int argc, char **argv)
{
  std::vector<std::string_view> arguments;
  arguments.reserve (argc > 1 ? static_cast<std::size_t> (argc - 1) : 0U);

  for (int index = 1; index < argc; ++index)
    {
      arguments.emplace_back (argv[index]);
    }

  const auto exit_code = darm::cli::dispatch (
      { arguments.data (), arguments.size () }, std::cout, std::cerr);
  return static_cast<int> (exit_code);
}
