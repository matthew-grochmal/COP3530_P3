#include "Graph.h"
#include <fstream>
#include <sstream>
#include <queue>
#include <unordered_set>
#include <limits>
#include <functional>

namespace {
    // Helper function to remove extra whitespace
    string trim(const string &value) {
        size_t first = value.find_first_not_of(" \t\r\n");
        if (first == string::npos) {
            return "";
        }
        size_t last = value.find_last_not_of(" \t\r\n");
        return value.substr(first, last - first + 1);
    }

    // Helper function to separate CSV values
    vector<string> splitCSV(const string &line) {

        vector<string> fields;
        string field;
        stringstream stream(line);

        while (getline(stream, field, ',')) {
            fields.push_back(trim(field));
        }

        return fields;
    }

    // Helper function to convert text into an integer
    bool parseInteger(const string &text, int &number) {

        stringstream stream(text);

        stream >> number;

        if (stream.fail()) {
            return false;
        }

        char extra;

        if (stream >> extra) {
            return false;
        }

        return true;
    }
}

// Constructor
Graph::Graph() {
}

// Creates a consistent edge key
pair<int, int> Graph::makeEdgeKey(int location1, int location2) {
    if (location1 < location2) {
        return {location1, location2};
    }
    return {location2, location1};
}

// Loads campus edges from the CSV file
bool Graph::loadEdges(const string &filepath) {
    ifstream edgesFile(filepath);
    if (!edgesFile.is_open()) {
        return false;
    }

    // Temp data structures
    unordered_map<int, vector<Edge>> newAdjacencyList;
    unordered_map<int, string> newLocationNames;
    string line;

    // Skip the header row
    if (!getline(edgesFile, line)) {
        return false;
    }

    while (getline(edgesFile, line)) {
        if (trim(line).empty()) {
            continue;
        }
        vector<string> fields = splitCSV(line);
        if (fields.size() != 5) {
            return false;
        }
        int location1;
        int location2;
        int weight;

        if (!parseInteger(fields[0], location1) ||
            !parseInteger(fields[1], location2) ||
            !parseInteger(fields[4], weight)) {
            return false;
        }
        if (location1 <= 0 || location2 <= 0 ||
            location1 == location2 || weight <= 0) {
            return false;
        }
        // Check whether location names are consistent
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

        // Add both directions because the graph is undirected
        newAdjacencyList[location1].push_back({location2, weight});
        newAdjacencyList[location2].push_back({location1, weight});
    }
    if (newAdjacencyList.empty() || newLocationNames.empty()) {
        return false;
    }
    // Save the successfully loaded data
    adjacencyList = newAdjacencyList;
    locationNames = newLocationNames;
    closedEdges.clear();
    return true;
}

// Checks whether a location exists
bool Graph::hasLocation(int locationID) const {
    return adjacencyList.find(locationID) != adjacencyList.end();
}

// Checks whether two locations have a direct connection
bool Graph::hasEdge(int location1, int location2) const {
    if (!hasLocation(location1)) {
        return false;
    }
    for (const Edge &edge : adjacencyList.at(location1)) {
        if (edge.destination == location2) {
            return true;
        }
    }
    return false;
}

// Toggles the closure of multiple edges
bool Graph::toggleEdgesClosure(const vector<pair<int, int>> &edges) {
    // Make sure all edges exist before changing anything
    for (const pair<int, int> &edge : edges) {
        if (!hasEdge(edge.first, edge.second)) {
            return false;
        }
    }

    // Toggle each edge
    for (const pair<int, int> &edge : edges) {

        pair<int, int> edgeKey = makeEdgeKey(edge.first, edge.second);

        auto closedEdge = closedEdges.find(edgeKey);

        if (closedEdge != closedEdges.end()) {
            closedEdges.erase(closedEdge);
        }
        else {
            closedEdges.insert(edgeKey);
        }
    }

    return true;
}

// Checks whether an edge is open, closed, or nonexistent
string Graph::checkEdgeStatus(int location1, int location2) const {
    if (!hasEdge(location1, location2)) {
        return "DNE";
    }
    pair<int, int> edgeKey = makeEdgeKey(location1, location2);
    if (closedEdges.find(edgeKey) != closedEdges.end()) {
        return "closed";
    }
    return "open";
}

// Checks whether two locations are connected using BFS
bool Graph::isConnected(int startID, int endID) const {
    if (!hasLocation(startID) || !hasLocation(endID)) {
        return false;
    }

    queue<int> locations;
    unordered_set<int> visited;

    // Start at the first location
    locations.push(startID);
    visited.insert(startID);

    while (!locations.empty()) {
        int current = locations.front();
        locations.pop();

        if (current == endID) {
            return true;
        }

        // Check every neighboring location
        for (const Edge &edge : adjacencyList.at(current)) {
            int nextLocation = edge.destination;
            pair<int, int> edgeKey = makeEdgeKey(current, nextLocation);

            // Skip closed roads
            if (closedEdges.find(edgeKey) != closedEdges.end()) {
                continue;
            }

            // Skip locations already visited
            if (visited.find(nextLocation) == visited.end()) {
                visited.insert(nextLocation);
                locations.push(nextLocation);
            }
        }
    }
    return false;
}

// Finds the shortest paths from a starting location using Dijkstra
Graph::ShortestPathResult Graph::dijkstra(int startID) const {
    ShortestPathResult result;

    // Set every location's initial distance to infinity
    for (const auto &location : adjacencyList) {
        result.distances[location.first] = numeric_limits<int>::max();
    }
    if (!hasLocation(startID)) {
        return result;
    }

    // Process the closest location first
    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> locations;
    result.distances[startID] = 0;
    locations.push({0, startID});

    while (!locations.empty()) {
        int currentDistance = locations.top().first;
        int currentLocation = locations.top().second;

        locations.pop();

        // Skip outdated entries
        if (currentDistance != result.distances[currentLocation]) {
            continue;
        }

        // Check every neighboring location
        for (const Edge &edge : adjacencyList.at(currentLocation)) {
            int nextLocation = edge.destination;
            pair<int, int> edgeKey = makeEdgeKey(currentLocation, nextLocation);

            // Skip closed roads
            if (closedEdges.find(edgeKey) != closedEdges.end()) {
                continue;
            }

            // Prevent integer overflow
            if (currentDistance > numeric_limits<int>::max() - edge.weight) {
                continue;
            }
            int newDistance = currentDistance + edge.weight;

            // Update if a shorter path is found
            if (newDistance < result.distances[nextLocation]) {

                result.distances[nextLocation] = newDistance;
                result.previous[nextLocation] = currentLocation;

                locations.push({newDistance, nextLocation});
            }
        }
    }
    return result;
}

// Calculates the minimum spanning tree cost using Prim's algorithm
int Graph::minimumSpanningTreeCost( const vector<int> &locations, int startID) const {

    if (locations.empty() || !hasLocation(startID)) {
        return -1;
    }

    // Build a set of locations belonging to the zone
    unordered_set<int> zoneSet(locations.begin(), locations.end());

    if (zoneSet.find(startID) == zoneSet.end()) {
        return -1;
    }
    for (int location : zoneSet) {
        if (!hasLocation(location)) {
            return -1;
        }
    }

    // Keep track of locations included in the MST
    unordered_set<int> visited;

    // Process the cheapest edge first
    priority_queue<pair<int, int>, vector<pair<int, int>>, greater<pair<int, int>>> edgesToCheck;

    int totalCost = 0;

    // Start at the residence
    visited.insert(startID);

    // Add eligible edges from the starting location
    for (const Edge &edge : adjacencyList.at(startID)) {
        int nextLocation = edge.destination;

        if (zoneSet.find(nextLocation) == zoneSet.end()) {
            continue;
        }
        pair<int, int> edgeKey = makeEdgeKey(startID, nextLocation);

        if (closedEdges.find(edgeKey) != closedEdges.end()) {
            continue;
        }
        edgesToCheck.push({edge.weight, nextLocation});
    }

    // Continue until every zone location is included
    while (!edgesToCheck.empty() && visited.size() < zoneSet.size()) {
        int edgeWeight = edgesToCheck.top().first;
        int nextLocation = edgesToCheck.top().second;
        edgesToCheck.pop();

        // Skip locations already included
        if (visited.find(nextLocation) != visited.end()) {
            continue;
        }
        visited.insert(nextLocation);
        totalCost += edgeWeight;

        // Add eligible edges from the new location
        for (const Edge &edge : adjacencyList.at(nextLocation)) {
            int neighbor = edge.destination;

            if (zoneSet.find(neighbor) == zoneSet.end()) {
                continue;
            }
            if (visited.find(neighbor) != visited.end()) {
                continue;
            }
            pair<int, int> edgeKey = makeEdgeKey(nextLocation, neighbor);

            if (closedEdges.find(edgeKey) != closedEdges.end()) {
                continue;
            }
            edgesToCheck.push({edge.weight, neighbor});
        }
    }

    // Make sure every zone location was connected
    if (visited.size() != zoneSet.size()) {
        return -1;
    }\
    return totalCost;
}
