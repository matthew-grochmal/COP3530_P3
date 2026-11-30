#include <catch2/catch_test_macros.hpp>
#include <iostream>

// change if you choose to use a different header name
#include "CampusCompass.h"

using namespace std;

// the syntax for defining a test is below. It is important for the name to be
// unique, but you can group multiple tests with [tags]. A test can have
// [multiple][tags] using that syntax.
TEST_CASE("Campus CSV files load successfully", "[csv]") {

  CampusCompass compass;
  REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

}

TEST_CASE("Campus CSV loading rejects missing files", "[csv]") {
  CampusCompass compass;

  REQUIRE_FALSE(
      compass.ParseCSV("data/missing_edges.csv", "data/classes.csv")
  );

}

