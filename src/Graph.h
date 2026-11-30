#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include <set>
#include <utility>
using namespace std;

class Graph {
public:
    // Stores the results of Dijkstra's algorithm
    struct ShortestPathResult {
        unordered_map<int, int> distances;
        unordered_map<int, int> previous;
    };
    Graph();
    bool loadEdges(const string &filepath);
    bool hasLocation(int locationID) const;
    bool hasEdge(int location1, int location2) const;
    bool toggleEdgesClosure(const vector<pair<int, int>> &edges);
    string checkEdgeStatus(int location1, int location2) const;
    bool isConnected(int startID, int endID) const;
    ShortestPathResult dijkstra(int startID) const;
    int minimumSpanningTreeCost(
        const vector<int> &locations,
        int startID
    ) const;

private:
    struct Edge {
        int destination;
        int weight;
    };
    unordered_map<int, vector<Edge>> adjacencyList;
    unordered_map<int, string> locationNames;
    set<pair<int, int>> closedEdges;
    static pair<int, int> makeEdgeKey(int location1, int location2);
};
