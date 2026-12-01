// #include <catch2/catch_test_macros.hpp>
// #include <iostream>
// #include <sstream>
// #include "CampusCompass.h"
// using namespace std;
//
// string captureOutput(CampusCompass &compass, const string &command) {
//     ostringstream output;
//     streambuf *oldOutput = cout.rdbuf(output.rdbuf());
//     compass.ParseCommand(command);
//     cout.rdbuf(oldOutput);
//     return output.str();
// }
//
// TEST_CASE("Campus CSV files load successfully", "[csv]") {
//     CampusCompass compass;
//
//     REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));
// }
//
// TEST_CASE("Valid student insertion", "[student]") {
//     CampusCompass compass;
//
//     REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));
//
//     REQUIRE(captureOutput(
//         compass,
//         "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
//     ) == "successful\n");
// }
//
// TEST_CASE("Road closure status", "[roads]") {
//     CampusCompass compass;
//
//     REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));
//
//     REQUIRE(captureOutput(
//         compass,
//         "toggleEdgesClosure 1 1 2"
//     ) == "successful\n");
//
//     REQUIRE(captureOutput(
//         compass,
//         "checkEdgeStatus 1 2"
//     ) == "closed\n");
// }
//
// TEST_CASE("Shortest paths and Student Zone", "[algorithms]") {
//     CampusCompass compass;
//
//     REQUIRE(compass.ParseCSV("data/edges.csv", "data/classes.csv"));
//
//     REQUIRE(captureOutput(
//         compass,
//         "insert \"Matthew Smith\" 12345678 20 2 COP3530 MAC2311"
//     ) == "successful\n");
//
//     string expectedShortest = R"(Time For Shortest Edges: Matthew Smith
// COP3530: 20
// MAC2311: 15
// )";
//
//     REQUIRE(captureOutput(
//         compass,
//         "printShortestEdges 12345678"
//     ) == expectedShortest);
//
//     REQUIRE(captureOutput(
//         compass,
//         "printStudentZone 12345678"
//     ) == "Student Zone Cost For Matthew Smith: 22\n");
// }