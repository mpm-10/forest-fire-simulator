#ifndef ENVIRONMENT_VARIABLES_HPP
#define ENVIRONMENT_VARIABLES_HPP

#include <fstream>
#include <sstream>
#include "StringModifiers.hpp"
using namespace std;

struct EnvironmentVariables{
    int sensorsPerLine = 10;
    int sensorsPerColumn = 10;

    int updateDelay = 1000;
    int fireOutbreakDelay = 5000;
    int checkForestAlertsDelay = 1000;
    int checkForestHealthSensorsDelay = 1000;

    int checkFireOutbreaksDelay = 1000;
    int checkSensorAlertsDelay = 1000;
    int checkAdjacentHealthSensorsDelay = 1000;
    int sensorBurnedOutDelay = 3000;

    void forEach(auto&& fn);
    void loadEnv();
};
static EnvironmentVariables env;

inline void EnvironmentVariables::forEach(auto&& fn){
    fn("sensorsPerLine", sensorsPerLine);
    fn("sensorsPerColumn", sensorsPerColumn);
    fn("updateDelay", updateDelay);
    fn("fireOutbreakDelay", fireOutbreakDelay);
    fn("checkForestAlertsDelay", checkForestAlertsDelay);
    fn("checkForestHealthSensorsDelay", checkForestHealthSensorsDelay);
    fn("checkFireOutbreaksDelay", checkFireOutbreaksDelay);
    fn("checkSensorAlertsDelay", checkSensorAlertsDelay);
    fn("checkAdjacentHealthSensorsDelay", checkAdjacentHealthSensorsDelay);
    fn("sensorBurnedOutDelay", sensorBurnedOutDelay);
}

inline void EnvironmentVariables::loadEnv(){
    int buffer;
    string line, key, value, inputFile;
    stringstream output;
    bool capitalizeNext;
    ifstream file;
    size_t position;

    inputFile = ".env";
    file = ifstream(inputFile);
    if (!file.is_open()) { return; }

    while (getline(file, line)){
        line = trim(line);
        if (line.empty() || line.at(0) == '#'){ continue; }
        
        position = line.find('=');
        if (position == string::npos) { continue; }

        key = trim(line.substr(0, position));
        value = trim(line.substr(position + 1, line.size()));
        value = unquote(value);
        if (key.empty() || value.empty()) { continue; }

        capitalizeNext = false;
        for (auto it = key.begin(); it != key.end();){
            if ((*it) == '_'){
                it = key.erase(it);
                capitalizeNext = true;
                continue;
            } else {
                if (capitalizeNext){
                    (*it) = toupper((*it));
                    capitalizeNext = false;
                } else { (*it) = tolower((*it)); }
                it++;
            }
        }

        output << value;
        output >> buffer;

        this->forEach([&](const string& storedKey, int& storedValue) {
            if (storedKey == key){ storedValue = buffer; }
        });

        output.str("");
        output.clear();
    }
};

#endif