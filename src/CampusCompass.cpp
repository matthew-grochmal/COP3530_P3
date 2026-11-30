#include "CampusCompass.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
using namespace std;

// Helper function to remove extra whitespace.
string trim(const string &value) {
    size_t first = value.find_first_not_of(" \t\r\n");

    if (first == string::npos) {
        return "";
    }

    size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

// Helper function to separate CSV values.
vector<string> splitCSV(const string &line) {
    vector<string> fields;
    string field;
    stringstream stream(line);

    while (getline(stream, field, ',')) {
        fields.push_back(trim(field));
    }

    return fields;
}

// Helper function to convert a string to an integer
bool parseInteger(const string &text, int &number) {
    stringstream stream(text);

    stream >> number;

    if (stream.fail()) {
        return false;
    }

    char extra;

    // Makes sure there are no extra characters
    if (stream >> extra) {
        return false;
    }

    return true;
}


// Initial constructor
CampusCompass::CampusCompass() {
    // Maps and vectors will initialize themselves automatically
}


// Load the campus graph and class information.
bool CampusCompass::ParseCSV(
    const string &edges_filepath,
    const string &classes_filepath) {
    ifstream edgesFile(edges_filepath);
    ifstream classesFile(classes_filepath);

    // Check to make sure whether both files opened successfully
    if (!edgesFile.is_open() || !classesFile.is_open()) {
        return false;
    }

    // Temp data structures
    // We make sure to only save them to the object after successful loading

    unordered_map<int, vector<Edge>> newGraph;
    unordered_map<int, string> newLocationNames;
    unordered_map<string, ClassInfo> newClassInfo;

    string line;

    // First part

    // Skip the header row
    if (!getline(edgesFile, line)) {
        return false;
    }

    while (getline(edgesFile, line)) {

        if (trim(line).empty()) {
            continue;
        }

        vector<string> fields = splitCSV(line);

        // Each edge should contain exactly 5 fields
        if (fields.size() != 5) {
            return false;
        }

        int location1;
        int location2;
        int weight;

        // Converts the location IDs and edge weight
        if (!parseInteger(fields[0], location1) ||
            !parseInteger(fields[1], location2) ||
            !parseInteger(fields[4], weight)) {
            return false;
        }

        if (location1 <= 0 || location2 <= 0 ||
            location1 == location2 || weight <= 0) {
            return false;
        }

        // Check to make sure that existing location IDs have consistent names
        if (newLocationNames.find(location1) != newLocationNames.end() &&
            newLocationNames[location1] != fields[2]) {
            return false;
        }

        if (newLocationNames.find(location2) != newLocationNames.end() &&
            newLocationNames[location2] != fields[3]) {
            return false;
        }

        // Store the building names
        newLocationNames[location1] = fields[2];
        newLocationNames[location2] = fields[3];

        // Add the edge in both directions
        // This makes sure our graph undirected

        newGraph[location1].push_back({location2, weight});
        newGraph[location2].push_back({location1, weight});
    }


    // Second part

    // Skip the header row again
    if (!getline(classesFile, line)) {
        return false;
    }

    while (getline(classesFile, line)) {

        if (trim(line).empty()) {
            continue;
        }

        vector<string> fields = splitCSV(line);

        // Each class should contain exactly 4 fields
        if (fields.size() != 4) {
            return false;
        }

        int locationID;

        if (!parseInteger(fields[1], locationID)) {
            return false;
        }

        // Make sure the class location exists in our graph
        if (newGraph.find(locationID) == newGraph.end()) {
            return false;
        }

        // Makes sure the class isn't already loaded
        if (newClassInfo.find(fields[0]) != newClassInfo.end()) {
            return false;
        }

        // Store the classes information
        ClassInfo info;

        info.locationId = locationID;
        info.startTime = fields[2];
        info.endTime = fields[3];

        newClassInfo[fields[0]] = info;
    }


    // The third part

    if (newGraph.empty() ||
        newLocationNames.empty() ||
        newClassInfo.empty()) {
        return false;
    }

    // Copy the successfully loaded information into our CampusCompass object

    graph = newGraph;
    locationNames = newLocationNames;
    classInfo = newClassInfo;

    // Clear any old student or closure information
    students.clear();
    closedEdges.clear();

    return true;
}


// Process commands entered by the user
bool CampusCompass::ParseCommand(const string &command) {

    // Still gotta implement this later

    (void)command;

    return false;
}
