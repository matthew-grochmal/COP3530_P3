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

TEST_CASE("Drop class from student", "[dropClass]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE(compass.ParseCommand("dropClass 12345678 COP3530"));

    // The student should still exist with MAC2311
    REQUIRE(compass.ParseCommand("dropClass 12345678 MAC2311"));

    // The student should now be removed
    REQUIRE_FALSE(compass.ParseCommand("remove 12345678"));
}

TEST_CASE("Drop class from nonexistent student", "[dropClass]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE_FALSE(compass.ParseCommand(
        "dropClass 12345678 COP3530"
    ));
}

TEST_CASE("Drop class student does not have", "[dropClass]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE_FALSE(compass.ParseCommand(
        "dropClass 12345678 CDA3101"
    ));
}

TEST_CASE("Replace class successfully", "[replaceClass]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE(compass.ParseCommand(
        "replaceClass 12345678 COP3530 CDA3101"
    ));

    // Verify the replacement class is now enrolled
    REQUIRE(compass.ParseCommand(
        "dropClass 12345678 CDA3101"
    ));

    // Verify the original class is no longer enrolled
    REQUIRE_FALSE(compass.ParseCommand(
        "dropClass 12345678 COP3530"
    ));
}

TEST_CASE("Replace class already enrolled", "[replaceClass]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE_FALSE(compass.ParseCommand(
        "replaceClass 12345678 COP3530 MAC2311"
    ));
}

TEST_CASE("Replace class that student does not have", "[replaceClass]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE_FALSE(compass.ParseCommand(
        "replaceClass 12345678 CDA3101 EEL3701"
    ));
}

TEST_CASE("Replace class with nonexistent class", "[replaceClass]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE_FALSE(compass.ParseCommand(
        "replaceClass 12345678 COP3530 ZZZ9999"
    ));
}

TEST_CASE("Remove class from multiple students", "[removeClass]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE(compass.ParseCommand(
        "insert \"John Smith\" 87654321 20 1 COP3530"
    ));

    REQUIRE(compass.ParseCommand("removeClass COP3530"));

    // Both students should no longer have COP3530
    REQUIRE(compass.ParseCommand("dropClass 12345678 MAC2311"));

    // John had only COP3530, so he should have been deleted
    REQUIRE_FALSE(compass.ParseCommand("remove 87654321"));
}

TEST_CASE("Remove class with no enrolled students", "[removeClass]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE_FALSE(compass.ParseCommand("removeClass COP3530"));
}

TEST_CASE("Remove nonexistent class", "[removeClass]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE_FALSE(compass.ParseCommand("removeClass ZZZ9999"));
}
