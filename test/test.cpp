#include <catch2/catch_test_macros.hpp>
#include <iostream>
#include <sstream>
#include "CampusCompass.h"
using namespace std;

// helper func to temp redirect cout
string captureOutput(CampusCompass &compass, const string &command) {
    ostringstream output;
    streambuf *oldOutput = cout.rdbuf(output.rdbuf());
    compass.ParseCommand(command);
    cout.rdbuf(oldOutput);
    return output.str();
}

//csv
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

//student management
TEST_CASE("Valid student insertion", "[insert][student]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));
}
TEST_CASE("Duplicate UFID insertion fails", "[insert][student]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE_FALSE(compass.ParseCommand(
        "insert \"John Smith\" 12345678 20 2 COP3530 MAC2311"
    ));
}
TEST_CASE("Invalid UFID insertion fails", "[insert][student]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE_FALSE(compass.ParseCommand(
        "insert \"Matthew Smith\" 1234567 20 2 COP3530 MAC2311"
    ));
}
TEST_CASE("Remove existing student", "[remove][student]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE(compass.ParseCommand("remove 12345678"));

    // The student should no longer exist
    REQUIRE_FALSE(compass.ParseCommand("remove 12345678"));
}
TEST_CASE("Remove nonexistent student", "[remove][student]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE_FALSE(compass.ParseCommand("remove 12345678"));
}
TEST_CASE("Remove student with invalid UFID", "[remove][student]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE_FALSE(compass.ParseCommand("remove 1234567"));
}
TEST_CASE("Drop class from student", "[dropClass][student]") {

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
TEST_CASE("Drop class from nonexistent student", "[dropClass][student]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE_FALSE(compass.ParseCommand(
        "dropClass 12345678 COP3530"
    ));
}
TEST_CASE("Drop class student does not have", "[dropClass][student]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE_FALSE(compass.ParseCommand(
        "dropClass 12345678 CDA3101"
    ));
}
TEST_CASE("Replace class successfully", "[replaceClass][student]") {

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
TEST_CASE("Replace class already enrolled", "[replaceClass][student]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE_FALSE(compass.ParseCommand(
        "replaceClass 12345678 COP3530 MAC2311"
    ));
}
TEST_CASE("Replace class that student does not have", "[replaceClass][student]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE_FALSE(compass.ParseCommand(
        "replaceClass 12345678 CDA3101 EEL3701"
    ));
}
TEST_CASE("Replace class with nonexistent class", "[replaceClass][student]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    REQUIRE_FALSE(compass.ParseCommand(
        "replaceClass 12345678 COP3530 ZZZ9999"
    ));
}
TEST_CASE("Remove class from multiple students", "[removeClass][student]") {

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
TEST_CASE("Remove class with no enrolled students", "[removeClass][student]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE_FALSE(compass.ParseCommand("removeClass COP3530"));
}
TEST_CASE("Remove nonexistent class", "[removeClass][student]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE_FALSE(compass.ParseCommand("removeClass ZZZ9999"));
}

//roads management
TEST_CASE("Toggle one edge closure", "[toggleEdgesClosure][roads]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand("toggleEdgesClosure 1 1 2"));

    // Toggle the same edge again to reopen it
    REQUIRE(compass.ParseCommand("toggleEdgesClosure 1 2 1"));
}
TEST_CASE("Toggle multiple edge closures", "[toggleEdgesClosure][roads]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand("toggleEdgesClosure 2 1 2 1 4"));
}
TEST_CASE("Reject incomplete edge closure command", "[toggleEdgesClosure][roads]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE_FALSE(compass.ParseCommand("toggleEdgesClosure 2 1 2"));
}
TEST_CASE("Check open edge status", "[checkEdgeStatus][roads]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(captureOutput(compass, "checkEdgeStatus 1 2") == "open\n");
}
TEST_CASE("Check closed edge status", "[checkEdgeStatus][roads]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(captureOutput(compass, "toggleEdgesClosure 1 1 2") == "successful\n");

    REQUIRE(captureOutput(compass, "checkEdgeStatus 1 2") == "closed\n");

    // Check that reversing the location order gives the same result
    REQUIRE(captureOutput(compass, "checkEdgeStatus 2 1") == "closed\n");
}
TEST_CASE("Check nonexistent edge status", "[checkEdgeStatus][roads]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(captureOutput(compass, "checkEdgeStatus 99999 100000") == "DNE\n");
}
TEST_CASE("Check connected locations", "[isConnected][roads]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(captureOutput(compass, "isConnected 1 2") == "successful\n");
}
TEST_CASE("Check disconnected locations", "[isConnected][roads]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    // Both locations exist but belong to separate components
    REQUIRE(captureOutput(compass, "isConnected 1 26") == "unsuccessful\n");
}
TEST_CASE("Check connectivity after closing an edge", "[isConnected][roads]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    // Locations 26 and 36 are connected by a single edge
    REQUIRE(compass.ParseCommand("toggleEdgesClosure 1 26 36"));

    REQUIRE(captureOutput(compass, "isConnected 26 36") == "unsuccessful\n");
}

//algorithms
TEST_CASE("Print shortest distances", "[dijkstra][algorithms]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 MAC2311 COP3530"
    ));

    string expected = R"(Time For Shortest Edges: Matthew Smith
COP3530: 20
MAC2311: 15
)";

    REQUIRE(captureOutput(compass, "printShortestEdges 12345678") == expected);
}
TEST_CASE("Print shortest distances with unreachable class", "[dijkstra][algorithms]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 1 ENC1102"
    ));

    string expected = R"(Time For Shortest Edges: Matthew Smith
ENC1102: -1
)";

    REQUIRE(captureOutput(compass, "printShortestEdges 12345678") == expected);
}
TEST_CASE("Print shortest distances with a closed edge", "[dijkstra][algorithms]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 1 COP3530"
    ));

    REQUIRE(compass.ParseCommand("toggleEdgesClosure 1 8 20"));

    string expected = R"(Time For Shortest Edges: Matthew Smith
COP3530: -1
)";

    REQUIRE(captureOutput(compass, "printShortestEdges 12345678") == expected);
}
TEST_CASE("Calculate Student Zone cost", "[student zone][algorithms]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
    ));

    string expected =
        "Student Zone Cost For Matthew Smith: 22\n";

    REQUIRE(captureOutput(
        compass, "printStudentZone 12345678"
    ) == expected);
}
TEST_CASE("Student Zone with one class", "[student zone][algorithms]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE(compass.ParseCommand(
        "insert \"Matthew Smith\" 12345678 20 1 COP3530"
    ));

    string expected =
        "Student Zone Cost For Matthew Smith: 20\n";

    REQUIRE(captureOutput(
        compass, "printStudentZone 12345678"
    ) == expected);
}
TEST_CASE("Student Zone rejects nonexistent student", "[student zone][algorithms]") {

    CampusCompass compass;

    REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));

    REQUIRE_FALSE(compass.ParseCommand("printStudentZone 12345678"));
}
