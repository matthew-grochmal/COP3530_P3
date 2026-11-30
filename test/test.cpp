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

TEST_CASE("Valid student insertion", "[insert]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));
}

TEST_CASE("Duplicate UFID insertion fails", "[insert]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE_FALSE(compass.ParseCommand(
        "insert \"John Smith\" 12345678 20 2 COP3530 MAC2311"
    ));
}

TEST_CASE("Invalid UFID insertion fails", "[insert]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE_FALSE(compass.ParseCommand(
        "insert \"Matthew Smith\" 1234567 20 2 COP3530 MAC2311"
    ));
}

TEST_CASE("Remove existing student", "[remove]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE(compass.ParseCommand("remove 12345678"));

    // The student should no longer exist
    REQUIRE_FALSE(compass.ParseCommand("remove 12345678"));
}

TEST_CASE("Remove nonexistent student", "[remove]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE_FALSE(compass.ParseCommand("remove 12345678"));
}

TEST_CASE("Remove student with invalid UFID", "[remove]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE_FALSE(compass.ParseCommand("remove 1234567"));
}
