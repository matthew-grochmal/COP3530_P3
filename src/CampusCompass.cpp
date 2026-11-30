#include "CampusCompass.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <limits>
#include <set>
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

// Checks if a UFID contains exactly 8 digits
bool isValidUFID(const string &id) {
    if (id.length() != 8) {
        return false;
    }
    for (char digit : id) {
        if (digit < '0' || digit > '9') {
            return false;
        }
    }
    return true;
}

// Checks if a name contains only letters and spaces
bool isValidName(const string &name) {
    if (name.empty()) {
        return false;
    }
    bool hasLetter = false;
    for (char character : name) {
        if ((character >= 'A' && character <= 'Z') ||
            (character >= 'a' && character <= 'z')) {
            hasLetter = true;
            }
        else if (character != ' ') {
            return false;
        }
    }
    return hasLetter;
}

// Checks for exactly 3 capital letters followed by 4 digits
bool isValidClassCode(const string &code) {
    if (code.length() != 7) {
        return false;
    }
    for (int i = 0; i < 3; i++) {
        if (code[i] < 'A' || code[i] > 'Z') {
            return false;
        }
    }
    for (int i = 3; i < 7; i++) {
        if (code[i] < '0' || code[i] > '9') {
            return false;
        }
    }
    return true;
}

// Initial constructor
CampusCompass::CampusCompass() {
    // Maps and vectors will initialize themselves automatically
}

// Load the campus graph and class information.
bool CampusCompass::ParseCSV( const string &edges_filepath, const string &classes_filepath) {

    // Create a temporary graph and load the edges
    Graph newGraph;

    if (!newGraph.loadEdges(edges_filepath)) {
        return false;
    }

    // Open the classes CSV file
    ifstream classesFile(classes_filepath);

    if (!classesFile.is_open()) {
        return false;
    }
    unordered_map<string, ClassInfo> newClassInfo;
    string line;

    // Skip the header row
    if (!getline(classesFile, line)) {
        return false;
    }

    // Read each class
    while (getline(classesFile, line)) {
        if (trim(line).empty()) {
            continue;
        }
        vector<string> fields = splitCSV(line);

        if (fields.size() != 4) {
            return false;
        }
        int locationID;

        if (!parseInteger(fields[1], locationID)) {
            return false;
        }

        // Make sure the class location exists
        if (!newGraph.hasLocation(locationID)) {
            return false;
        }

        // Reject duplicate class codes
        if (newClassInfo.find(fields[0]) != newClassInfo.end()) {
            return false;
        }

        // Store the class information
        ClassInfo info;

        info.startTime = fields[2];
        info.endTime = fields[3];
        info.locationId = locationID;
        newClassInfo[fields[0]] = info;
    }

    if (newClassInfo.empty()) {
        return false;
    }

    graph = newGraph;
    classInfo = newClassInfo;
    students.clear();

    return true;
}

vector<int> CampusCompass::GetStudentZoneLocations(const Student &student) const {
    // Find all shortest paths from the student's residence
    Graph::ShortestPathResult paths = graph.dijkstra(student.residenceId);

    // Store every location used in the Student Zone
    set<int> zoneLocations;
    zoneLocations.insert(student.residenceId);

    // Go through each of the student's classes
    for (const string &classCode : student.classes) {

        // Find the location of this class
        int classLocation = classInfo.at(classCode).locationId;

        // Check whether the class is reachable
        auto distance = paths.distances.find(classLocation);
        if (distance == paths.distances.end() ||
            distance->second == numeric_limits<int>::max()) {
            return {};
            }

        // Start at the class location
        int currentLocation = classLocation;

        zoneLocations.insert(currentLocation);

        // Follow the previous map backwards until we reach home
        while (currentLocation != student.residenceId) {
            auto previousLocation = paths.previous.find(currentLocation);

            if (previousLocation == paths.previous.end()) {
                return {};
            }

            // Move backward along the shortest path
            currentLocation = previousLocation->second;
            zoneLocations.insert(currentLocation);
        }
    }

    // Convert the set into a vector
    vector<int> result(zoneLocations.begin(), zoneLocations.end());
    return result;
}

int CampusCompass::CalculateStudentZone(const Student &student) const {
    // Get all locations used in the student's shortest paths
    vector<int> zoneLocations = GetStudentZoneLocations(student);

    if (zoneLocations.empty()) {
        return -1;
    }
    // Calculate the minimum spanning tree using the Graph class
    return graph.minimumSpanningTreeCost(zoneLocations, student.residenceId);
}

// Process commands entered by the user
bool CampusCompass::ParseCommand(const string &command) {
    stringstream input(command);
    string commandType;

    // Reads the command name
    if (!(input >> commandType)) {
        cout << "unsuccessful" << endl;
        return false;
    }

    // Handle remove command
    if (commandType == "remove") {
        string studentID;
        string extra;

        // Read the UFID and reject additional information
        if (!(input >> studentID) || (input >> extra)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Check UFID format
        if (!isValidUFID(studentID)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Search for the student
        auto student = students.find(studentID);
        if (student == students.end()) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Remove the student
        students.erase(student);
        cout << "successful" << endl;
        return true;
    }

    // Handle the dropClass command
    if (commandType == "dropClass") {
        string studentID;
        string classCode;
        string extra;

        // Read the student ID and class code
        if (!(input >> studentID >> classCode) || (input >> extra)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Validate the student ID and class code
        if (!isValidUFID(studentID) ||
            !isValidClassCode(classCode)) {

            cout << "unsuccessful" << endl;
            return false;
            }

        // Check if the class exists
        if (classInfo.find(classCode) == classInfo.end()) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Find the student
        auto student = students.find(studentID);
        if (student == students.end()) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Find the class in the student's class list
        auto classPosition = student->second.classes.begin();
        while (classPosition != student->second.classes.end() &&
               *classPosition != classCode) {
            classPosition++;
               }

        // Check whether the student has this class
        if (classPosition == student->second.classes.end()) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // If this is the student's only class, remove the student
        if (student->second.classes.size() == 1) {
            students.erase(student);
        }
        else {
            // Otherwise, remove only the specified class
            student->second.classes.erase(classPosition);
        }
        cout << "successful" << endl;
        return true;
    }

    // Handle replaceClass command
    if (commandType == "replaceClass") {
        string studentID;
        string oldCode;
        string newCode;
        string extra;

        // Read the student ID and both class codes
        if (!(input >> studentID >> oldCode >> newCode) ||
            (input >> extra)) {
            cout << "unsuccessful" << endl;
            return false;
            }

        // Validate the input formats
        if (!isValidUFID(studentID) || !isValidClassCode(oldCode) || !isValidClassCode(newCode)) {
            cout << "unsuccessful" << endl;
            return false;
            }

        // Make sure the replacement class exists
        if (classInfo.find(newCode) == classInfo.end()) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Find the student
        auto student = students.find(studentID);

        if (student == students.end()) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Check whether the student has both classes
        bool hasOldClass = false;
        bool hasNewClass = false;

        for (string code : student->second.classes) {
            if (code == oldCode) {
                hasOldClass = true;
            }
            if (code == newCode) {
                hasNewClass = true;
            }
        }

        // Reject invalid replacements
        if (!hasOldClass || hasNewClass) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Replace the old class with the new class
        for (string &code : student->second.classes) {
            if (code == oldCode) {
                code = newCode;
                break;
            }
        }
        cout << "successful" << endl;
        return true;
    }

    // Handle removeClass command
    if (commandType == "removeClass") {
        string classCode;
        string extra;

        // Read the class code
        if (!(input >> classCode) || (input >> extra)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Validate the class code
        if (!isValidClassCode(classCode)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Check whether the class exists
        if (classInfo.find(classCode) == classInfo.end()) {
            cout << "unsuccessful" << endl;
            return false;
        }
        int droppedCount = 0;

        // Go through every student
        auto student = students.begin();
        while (student != students.end()) {

            // Look through the student's classes
            auto classPosition = student->second.classes.begin();
            while (classPosition != student->second.classes.end() &&
                   *classPosition != classCode) {
                classPosition++;
                   }

            // Check whether the student has this class
            if (classPosition != student->second.classes.end()) {

                // Remove the class
                student->second.classes.erase(classPosition);
                droppedCount++;

                // Remove the student if they have no classes left
                if (student->second.classes.empty()) {
                    student = students.erase(student);
                }
                else {
                    student++;
                }
            }
            else {
                student++;
            }
        }

        // Reject the command if nobody was enrolled
        if (droppedCount == 0) {
            cout << "unsuccessful" << endl;
            return false;
        }
        cout << droppedCount << endl;
        return true;
    }

    // Handle toggleEdgesClosure command
    if (commandType == "toggleEdgesClosure") {
        int numberOfEdges;

        // Read the number of edges
        if (!(input >> numberOfEdges) || numberOfEdges < 0) {
            cout << "unsuccessful" << endl;
            return false;
        }
        vector<pair<int, int>> edgesToToggle;

        // Read all location pairs
        for (int i = 0; i < numberOfEdges; i++) {
            int location1;
            int location2;

            if (!(input >> location1 >> location2)) {
                cout << "unsuccessful" << endl;
                return false;
            }
            edgesToToggle.push_back({location1, location2});
        }

        // Reject extra information
        string extra;

        if (input >> extra) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Ask the Graph object to toggle the edges
        if (!graph.toggleEdgesClosure(edgesToToggle)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        cout << "successful" << endl;
        return true;
    }

    // Handle checkEdgeStatus command
    if (commandType == "checkEdgeStatus") {
        int location1;
        int location2;
        string extra;

        // Read both location IDs
        if (!(input >> location1 >> location2) || (input >> extra)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Ask the Graph object for the edge status
        cout << graph.checkEdgeStatus(location1, location2) << endl;
        return true;
    }

    // Handle isConnected command
    if (commandType == "isConnected") {\
        int startID;
        int endID;
        string extra;

        // Read both location IDs
        if (!(input >> startID >> endID) || (input >> extra)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Ask the Graph object whether a path exists
        if (graph.isConnected(startID, endID)) {
            cout << "successful" << endl;
        }
        else {
            cout << "unsuccessful" << endl;
        }
        return true;
    }

    // Handle printShortestEdges command
    if (commandType == "printShortestEdges") {
        string studentID;
        string extra;

        // Read the student ID
        if (!(input >> studentID) || (input >> extra)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Validate the student ID
        if (!isValidUFID(studentID)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Find the student
        auto student = students.find(studentID);

        if (student == students.end()) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Find the shortest paths from the student's residence
        Graph::ShortestPathResult paths = graph.dijkstra(student->second.residenceId);

        // Sort the student's classes alphabetically
        vector<string> sortedClasses = student->second.classes;

        sort(sortedClasses.begin(), sortedClasses.end());

        // Print the student's name
        cout << "Time For Shortest Edges: "
             << student->second.name << endl;

        // Print the shortest distance to each class
        for (const string &classCode : sortedClasses) {
            int locationID = classInfo.at(classCode).locationId;
            int shortestDistance = -1;
            auto distance = paths.distances.find(locationID);

            // Check whether the class location is reachable
            if (distance != paths.distances.end() &&
                distance->second != numeric_limits<int>::max()) {
                shortestDistance = distance->second;
                }
            cout << classCode << ": "
                 << shortestDistance << endl;
        }
        return true;
    }

    // Handle printStudentZone command
    if (commandType == "printStudentZone") {
        string studentID;
        string extra;

        // Read the student ID
        if (!(input >> studentID) || (input >> extra)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Validate the student ID
        if (!isValidUFID(studentID)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Find the student
        auto student = students.find(studentID);
        if (student == students.end()) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Calculate the student's zone cost
        int zoneCost = CalculateStudentZone(student->second);

        // Print the result
        cout << "Student Zone Cost For "
             << student->second.name << ": "
             << zoneCost << endl;
        return true;
    }

    // Handle insert command
    if (commandType != "insert") {
        cout << "unsuccessful" << endl;
        return false;
    }

    // Reads the quoted student name
    input >> ws;
    if (input.peek() != '"') {
        cout << "unsuccessful" << endl;
        return false;
    }

    // Skips the opening quotation mark
    input.get();
    string studentName;

    //Read everything until the closing quotation mark
    if (!getline(input, studentName, '"')) {
        cout << "unsuccessful" << endl;
        return false;
    }

    // Read the remaining student information
    string studentID;
    int residenceID;
    int numberOfClasses;

    if (!(input >> studentID >> residenceID >> numberOfClasses)) {
        cout << "unsuccessful" << endl;
        return false;
    }

    // Validate the basic student information.
    if (!isValidName(studentName) ||
        !isValidUFID(studentID) ||
        students.find(studentID) != students.end() ||
        !graph.hasLocation(residenceID) ||
        numberOfClasses < 1 ||
        numberOfClasses > 6) {

        cout << "unsuccessful" << endl;
        return false;
    }

    // Read the student's classes
    vector<string> classCodes;

    for (int i = 0; i < numberOfClasses; i++) {

        string classCode;

        if (!(input >> classCode)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Check class code format
        if (!isValidClassCode(classCode)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Check that the class actually exists
        if (classInfo.find(classCode) == classInfo.end()) {
            cout << "unsuccessful" << endl;
            return false;
        }

        classCodes.push_back(classCode);
    }

    // Reject additional unexpected information
    string extra;

    if (input >> extra) {
        cout << "unsuccessful" << endl;
        return false;
    }

    // All validation passed and create the student
    Student newStudent;

    newStudent.name = studentName;
    newStudent.residenceId = residenceID;
    newStudent.classes = classCodes;

    // Store the student using their UFID as the key
    students[studentID] = newStudent;

    cout << "successful" << endl;

    return true;
}
