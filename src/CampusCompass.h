#pragma once
#include <string>
#include <vector>
#include <set>
#include <utility>
#include <unordered_map>

using namespace std;

class CampusCompass {
private:
    struct Edge {
        int destination;
        int weight;
    };
    struct ClassInfo {
        int locationId;
        std::string startTime;
        std::string endTime;
    };
    struct Student {
        std::string name;
        int residenceId;
        std::vector<std::string> classes;
    };
    struct ShortestPathResult {
        unordered_map<int, int> distances;
        unordered_map<int, int> previous;
    };
    ShortestPathResult Dijkstra(int startID) const;
    vector<int> GetStudentZoneLocations(const Student &student) const;
    int CalculateStudentZone(const Student &student) const;
    std::unordered_map<int, std::vector<Edge>> graph;
    std::unordered_map<int, std::string> locationNames;
    std::unordered_map<std::string, ClassInfo> classInfo;
    std::unordered_map<std::string, Student> students;
    std::set<std::pair<int, int>> closedEdges;
public:
    CampusCompass();
    bool ParseCSV(const std::string &edges_filepath, const std::string &classes_filepath);
    bool ParseCommand(const std::string &command);
};
