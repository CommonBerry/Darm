// SPDX-License-Identifier: MIT

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_version_macros.hpp>

#include <string_view>

namespace
{
template <typename T>
concept Addable = requires (T left, T right) { left + right; };
} // namespace

TEST_CASE ("The test infrastructure is available", "[bootstrap]")
{
  STATIC_REQUIRE (CATCH_VERSION_MAJOR == 3);
  STATIC_REQUIRE (Addable<int>);

  constexpr std::string_view project_name{ "Darm" };
  REQUIRE (project_name.size () == 4);
}
