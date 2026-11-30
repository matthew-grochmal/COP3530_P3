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
bool CampusCompass::ParseCSV(const string &edges_filepath, const string &classes_filepath) {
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


CampusCompass::ShortestPathResult CampusCompass::Dijkstra(int startID) const {
    ShortestPathResult result;

    // Set every location's initial distance to infinity
    for (const auto &location : graph) {
        result.distances[location.first] = numeric_limits<int>::max();
    }

    // Make sure the starting location exists
    if (result.distances.find(startID) == result.distances.end()) {
        return result;
    }

    // Process the closest location first
    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> locations;

    // The distance from the starting location to itself is zero
    result.distances[startID] = 0;
    locations.push({0, startID});

    // Continue until there are no more locations to process
    while (!locations.empty()) {
        int currentDistance = locations.top().first;
        int currentLocation = locations.top().second;
        locations.pop();

        // Skip outdated entries
        if (currentDistance != result.distances[currentLocation]) {
            continue;
        }

        // Check every neighboring location
        for (const Edge &edge : graph.at(currentLocation)) {
            int nextLocation = edge.destination;

            // Store the edge in a consistent order
            pair<int, int> edgeKey;

            if (currentLocation < nextLocation) {
                edgeKey = {currentLocation, nextLocation};
            }
            else {
                edgeKey = {nextLocation, currentLocation};
            }

            // Skip closed edges
            if (closedEdges.find(edgeKey) != closedEdges.end()) {
                continue;
            }

            // Calculate the distance through this neighbor
            int newDistance = currentDistance + edge.weight;

            // Check whether we found a shorter path
            if (newDistance < result.distances[nextLocation]) {
                result.distances[nextLocation] = newDistance;

                // Remember the previous location
                result.previous[nextLocation] = currentLocation;
                locations.push({newDistance, nextLocation});
            }
        }
    }
    return result;
}

vector<int> CampusCompass::GetStudentZoneLocations(const Student &student) const {

    // Find all shortest paths from the student's residence
    ShortestPathResult paths = Dijkstra(student.residenceId);

    // Store every location that belongs to the Student Zone
    set<int> zoneLocations;

    // The residence is always included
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

            // Make sure a previous location exists
            if (previousLocation == paths.previous.end()) {
                return {};
            }

            // Move backward along the shortest path
            currentLocation = previousLocation->second;

            // Add this location to our collection
            zoneLocations.insert(currentLocation);
        }
    }

    // Convert the set into a vector
    vector<int> result(zoneLocations.begin(), zoneLocations.end());
    return result;
}

int CampusCompass::CalculateStudentZone(const Student &student) const {

    // Get every location used in the student's shortest paths
    vector<int> zoneLocations = GetStudentZoneLocations(student);
    if (zoneLocations.empty()) {
        return -1;
    }

    // Create a set for quickly checking whether a location belongs to the zone
    unordered_set<int> zoneSet(zoneLocations.begin(), zoneLocations.end());

    // Keep track of locations already included in the MST
    unordered_set<int> visited;

    // Process the cheapest edge first
    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> edgesToCheck;
    int totalCost = 0;

    // Start at the student's residence
    int startLocation = student.residenceId;
    visited.insert(startLocation);

    // Add the starting location's eligible edges
    for (const Edge &edge : graph.at(startLocation)) {
        int nextLocation = edge.destination;

        // Only consider locations inside the Student Zone
        if (zoneSet.find(nextLocation) == zoneSet.end()) {
            continue;
        }

        // Store the edge in a consistent order
        pair<int, int> edgeKey;

        if (startLocation < nextLocation) {
            edgeKey = {startLocation, nextLocation};
        }
        else {
            edgeKey = {nextLocation, startLocation};
        }

        // Skip closed edges
        if (closedEdges.find(edgeKey) != closedEdges.end()) {
            continue;
        }
        edgesToCheck.emplace(edge.weight, nextLocation);
    }

    // Continue until every zone location has been visited
    while (!edgesToCheck.empty() && visited.size() < zoneSet.size()) {

        // Get the cheapest available edge
        int edgeWeight = edgesToCheck.top().first;
        int nextLocation = edgesToCheck.top().second;
        edgesToCheck.pop();

        // Skip locations already included in the MST
        if (visited.find(nextLocation) != visited.end()) {
            continue;
        }

        // Add the new location to the MST
        visited.insert(nextLocation);
        totalCost += edgeWeight;

        // Look at all edges leaving the newly added location
        for (const Edge &edge : graph.at(nextLocation)) {
            int neighbor = edge.destination;

            // Only consider locations inside the Student Zone
            if (zoneSet.find(neighbor) == zoneSet.end()) {
                continue;
            }

            // Skip locations already visited
            if (visited.find(neighbor) != visited.end()) {
                continue;
            }

            // Store the edge in a consistent order
            pair<int, int> edgeKey;

            if (nextLocation < neighbor) {
                edgeKey = {nextLocation, neighbor};
            }
            else {
                edgeKey = {neighbor, nextLocation};
            }
            // Skip closed edges
            if (closedEdges.find(edgeKey) != closedEdges.end()) {
                continue;
            }
            edgesToCheck.emplace(edge.weight, neighbor);
        }
    }

    // Make sure every location was connected
    if (visited.size() != zoneSet.size()) {
        return -1;
    }
    return totalCost;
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

        // Read all the location pairs
        for (int i = 0; i < numberOfEdges; i++) {
            int location1;
            int location2;

            if (!(input >> location1 >> location2)) {
                cout << "unsuccessful" << endl;
                return false;
            }

            // Make sure the locations are connected
            auto location = graph.find(location1);
            if (location == graph.end()) {
                cout << "unsuccessful" << endl;
                return false;
            }

            bool edgeExists = false;
            for (const Edge &edge : location->second) {

                if (edge.destination == location2) {
                    edgeExists = true;
                    break;
                }
            }
            if (!edgeExists) {
                cout << "unsuccessful" << endl;
                return false;
            }

            // Store the pair in a consistent order
            if (location1 > location2) {
                edgesToToggle.push_back({location2, location1});
            }
            else {
                edgesToToggle.push_back({location1, location2});
            }
        }

        // Reject additional unexpected information
        string extra;
        if (input >> extra) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Toggle each edge
        for (pair<int, int> edge : edgesToToggle) {
            auto closedEdge = closedEdges.find(edge);
            if (closedEdge != closedEdges.end()) {
                closedEdges.erase(closedEdge);
            }
            else {
                closedEdges.insert(edge);
            }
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

        // Find the first location
        auto location = graph.find(location1);
        if (location == graph.end()) {
            cout << "DNE" << endl;
            return true;
        }

        // Check whether an edge connects the two locations
        bool edgeExists = false;

        for (const Edge &edge : location->second) {
            if (edge.destination == location2) {
                edgeExists = true;
                break;
            }
        }
        if (!edgeExists) {
            cout << "DNE" << endl;
            return true;
        }

        // Store the edge in a consistent order
        pair<int, int> edgeKey;

        if (location1 < location2) {
            edgeKey = {location1, location2};
        }
        else {
            edgeKey = {location2, location1};
        }

        // Check whether the edge is closed
        if (closedEdges.find(edgeKey) != closedEdges.end()) {
            cout << "closed" << endl;
        }
        else {
            cout << "open" << endl;
        }
        return true;
    }

    // Handle isConnected command
    if (commandType == "isConnected") {
        int startID;
        int endID;
        string extra;

        // Read the two location IDs
        if (!(input >> startID >> endID) || (input >> extra)) {
            cout << "unsuccessful" << endl;
            return false;
        }

        // Make sure both locations exist
        if (graph.find(startID) == graph.end() ||
            graph.find(endID) == graph.end()) {
            cout << "unsuccessful" << endl;
            return false;
            }

        // Create the BFS queue and visited set
        queue<int> locations;
        unordered_set<int> visited;

        // Start at the first location
        locations.push(startID);
        visited.insert(startID);

        // Continue until there are no more locations to visit
        while (!locations.empty()) {
            int current = locations.front();
            locations.pop();

            // Check whether we reached our destination
            if (current == endID) {
                cout << "successful" << endl;
                return true;
            }

            // Look through the current location's neighbors
            for (const Edge &edge : graph[current]) {
                int nextLocation = edge.destination;

                // Store the edge in a consistent order
                pair<int, int> edgeKey;

                if (current < nextLocation) {
                    edgeKey = {current, nextLocation};
                }
                else {
                    edgeKey = {nextLocation, current};
                }

                // Skip closed edges
                if (closedEdges.find(edgeKey) != closedEdges.end()) {
                    continue;
                }

                // Skip locations we already visited
                if (visited.find(nextLocation) == visited.end()) {
                    visited.insert(nextLocation);
                    locations.push(nextLocation);
                }
            }
        }

        // No available path was found
        cout << "unsuccessful" << endl;
        return false;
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
        ShortestPathResult paths = Dijkstra(student->second.residenceId);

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
        graph.find(residenceID) == graph.end() ||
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
