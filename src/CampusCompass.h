#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include "Graph.h"
using namespace std;

class CampusCompass {
private:
    struct ClassInfo {
        string startTime;
        string endTime;
        int locationId;
    };
    struct Student {
        string name;
        int residenceId;
        vector<string> classes;
    };

    Graph graph;
    unordered_map<string, ClassInfo> classInfo;
    unordered_map<string, Student> students;
    vector<int> GetStudentZoneLocations(const Student &student) const;
    int CalculateStudentZone(const Student &student) const;
public:
    CampusCompass();
    bool ParseCSV(const string &edges_filepath, const string &classes_filepath);
    bool ParseCommand(const string &command);
};
