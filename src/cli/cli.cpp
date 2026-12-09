// SPDX-License-Identifier: MIT

#include <darm/cli/cli.hpp>
#include <darm/version.hpp>

#include <algorithm>
#include <array>
#include <iomanip>
#include <ostream>
#include <string>
#include <string_view>

namespace darm::cli
{
namespace
{
struct Command
{
  std::string_view name;
  std::string_view description;
};

constexpr std::array<Command, 19> commands{ {
    { "new", "Create a new package" },
    { "init", "Add Darm to the current directory" },
    { "run", "Compile and execute a target" },
    { "repl", "Start an interactive session" },
    { "build", "Compile to bytecode or metadata" },
    { "check", "Type and ownership checks only" },
    { "test", "Run unit and integration tests" },
    { "fmt", "Format source files" },
    { "doc", "Generate documentation" },
    { "clean", "Remove build artifacts" },
    { "add", "Add a dependency" },
    { "remove", "Remove a dependency" },
    { "update", "Update the lockfile" },
    { "tree", "Print the dependency graph" },
    { "vendor", "Copy dependencies into the package" },
    { "publish", "Publish to the registry" },
    { "lsp", "Run the language server on stdio" },
    { "replay", "Replay a recorded execution trace (Experimental)" },
    { "fix", "Apply edition migrations" },
} };

void
print_help (std::ostream &output)
{
  output << "Usage: darm <command> [options] [arguments]\n\n"
         << "Commands:\n";

  for (const auto &command : commands)
    {
      output << "  " << std::left << std::setw (10) << command.name
             << command.description << '\n';
    }
}

void
print_usage_error (std::ostream &error, std::string_view message)
{
  error << "darm: " << message << '\n' << "Try 'darm --help' for usage.\n";
}

const Command *
find_command (std::string_view name)
{
  const auto command = std::find_if (commands.begin (), commands.end (),
                                     [name] (const Command &candidate)
                                       { return candidate.name == name; });
  return command != commands.end () ? &*command : nullptr;
}
} // namespace

ExitCode
dispatch (std::span<const std::string_view> arguments, std::ostream &output,
          std::ostream &error)
{
  if (arguments.empty ())
    {
      print_help (output);
      return ExitCode::success;
    }

  const auto &first = arguments.front ();
  if (first == "--version")
    {
      if (arguments.size () != 1)
        {
          print_usage_error (error,
                             "option '--version' does not accept arguments");
          return ExitCode::usage_error;
        }

      output << "darm " << darm::version << '\n';
      return ExitCode::success;
    }

  if (first == "--help")
    {
      if (arguments.size () != 1)
        {
          print_usage_error (error,
                             "option '--help' does not accept arguments");
          return ExitCode::usage_error;
        }

      print_help (output);
      return ExitCode::success;
    }

  if (first.starts_with ('-'))
    {
      print_usage_error (error,
                         "unknown option '" + std::string (first) + "'");
      return ExitCode::usage_error;
    }

  if (find_command (first) == nullptr)
    {
      print_usage_error (error,
                         "unknown command '" + std::string (first) + "'");
      return ExitCode::usage_error;
    }

  error << "darm: '" << first << "' is not implemented\n";
  return ExitCode::failure;
}
} // namespace darm::cli
