// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>
#include <darm/cli/cli.hpp>
#include <darm/version.hpp>

#include <array>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace
{
using darm::cli::ExitCode;

struct Result
{
  ExitCode code;
  std::string output;
  std::string error;
};

Result
invoke (std::vector<std::string_view> arguments)
{
  std::ostringstream output;
  std::ostringstream error;
  const auto code = darm::cli::dispatch (
      { arguments.data (), arguments.size () }, output, error);
  return { code, output.str (), error.str () };
}

constexpr std::array<std::string_view, 19> expected_commands{ {
    "new",    "init",    "run",   "repl",   "build",  "check",  "test",
    "fmt",    "doc",     "clean", "add",    "remove", "update", "tree",
    "vendor", "publish", "lsp",   "replay", "fix",
} };
} // namespace

TEST_CASE ("The CLI reports the project version", "[cli]")
{
  REQUIRE (darm::version == "0.1.0");

  const auto result = invoke ({ "--version" });
  REQUIRE (result.code == ExitCode::success);
  REQUIRE (result.output == "darm 0.1.0\n");
  REQUIRE (result.error.empty ());
}

TEST_CASE ("The CLI prints help without arguments", "[cli]")
{
  const auto result = invoke ({});
  REQUIRE (result.code == ExitCode::success);
  REQUIRE (result.output.starts_with (
      "Usage: darm <command> [options] [arguments]\n"));
  REQUIRE (result.error.empty ());
}

TEST_CASE ("The CLI help lists every documented command exactly once", "[cli]")
{
  const auto result = invoke ({ "--help" });
  REQUIRE (result.code == ExitCode::success);
  REQUIRE (result.error.empty ());

  for (const auto command : expected_commands)
    {
      CAPTURE (command);
      const auto command_line = "\n  " + std::string (command) + " ";
      const auto first = result.output.find (command_line);
      REQUIRE (first != std::string::npos);
      REQUIRE (result.output.find (command_line, first + command_line.size ())
               == std::string::npos);
    }
}

TEST_CASE ("Every documented command dispatches to a stub", "[cli]")
{
  for (const auto command : expected_commands)
    {
      CAPTURE (command);
      const auto result = invoke ({ command });
      REQUIRE (result.code == ExitCode::failure);
      REQUIRE (result.output.empty ());
      REQUIRE (result.error
               == "darm: '" + std::string (command)
                      + "' is not implemented\n");
    }
}

TEST_CASE ("The CLI rejects unknown commands and options", "[cli]")
{
  const auto unknown_command = invoke ({ "unknown" });
  REQUIRE (unknown_command.code == ExitCode::usage_error);
  REQUIRE (unknown_command.output.empty ());
  REQUIRE (
      unknown_command.error
      == "darm: unknown command 'unknown'\nTry 'darm --help' for usage.\n");

  const auto unknown_option = invoke ({ "--unknown" });
  REQUIRE (unknown_option.code == ExitCode::usage_error);
  REQUIRE (unknown_option.output.empty ());
  REQUIRE (
      unknown_option.error
      == "darm: unknown option '--unknown'\nTry 'darm --help' for usage.\n");
}

TEST_CASE ("Global options do not accept extra arguments", "[cli]")
{
  const auto version = invoke ({ "--version", "extra" });
  REQUIRE (version.code == ExitCode::usage_error);
  REQUIRE (version.output.empty ());

  const auto help = invoke ({ "--help", "extra" });
  REQUIRE (help.code == ExitCode::usage_error);
  REQUIRE (help.output.empty ());
}
