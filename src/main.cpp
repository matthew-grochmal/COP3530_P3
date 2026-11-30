#include <iostream>
#include <string>
#include <limits>
#include "CampusCompass.h"
using namespace std;

int main() {
    // Initialize the project
    CampusCompass compass;

    // Load campus data
    if (!compass.ParseCSV("data/edges.csv", "data/classes.csv")) {
        cerr << "Failed to load campus data" << endl;
        return 1;
    }

    // Read the number of commands
    int numberOfCommands;

    if (!(cin >> numberOfCommands)) {
        return 1;
    }

    // Clear the remaining newline
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    string command;

    // Process each command
    for (int i = 0; i < numberOfCommands; i++) {
        if (!getline(cin, command)) {
            break;
        }
        compass.ParseCommand(command);
    }
    return 0;
}
