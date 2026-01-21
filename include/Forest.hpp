#ifndef FOREST_HPP
#define FOREST_HPP

#include <iostream>
#include <sstream>
#include <fstream>
#include <deque>
#include <thread>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <memory>
#include <random>
#include "Sensor.hpp"
#include "utils/Sync.hpp"
#include "utils/EnvironmentVariables.hpp"
using namespace std;

class Forest{
    private:
        const string redColor = string("\e[31;102m");
        const string blueColor = string("\e[34;102m");
        const string blackColor = string("\e[90;102m");
        const string whiteColor = string("\e[97;102m");
        const string resetColor = string("\e[0m");
        const string clearTerminal = string("\033[2J\033[H");

        shared_ptr<Sync> sync;
        shared_ptr<ForestSync> forestSync;

        tuple<int, int> sensorsQuantity;
        int forestThreadsQuantity;
        int sensorThreadsQuantity;
        shared_ptr<atomic<int>> forestThreadsCounter;
        shared_ptr<atomic<int>> sensorThreadsCounter;

        shared_ptr<deque<char>> forestArea;
        shared_ptr<deque<shared_ptr<Alert>>> alerts;
        deque<shared_ptr<Sensor>> sensors;

        deque<thread> checkFireOutbreaksActivities;
        deque<thread> checkAlertsActivities;
        deque<thread> checkHealthSensorsActivities;

        thread fireOutbreakActivity;
        thread checkAlertsActivity;
        thread checkHealthSensorsActivity;
        thread updateActivity;

    public:
        Forest();
        void init();

        void buildForest();
        void activateSensors();
        void update();
        void fireOutbreak();
        void fireman(shared_ptr<Alert> alert);
        void checkAlerts();
        void checkHealthSensors();

        shared_ptr<Sync> getSync();
        void setSync(shared_ptr<Sync> sync);
        shared_ptr<ForestSync> getForestSync();
        void setForestSync(shared_ptr<ForestSync> forestSync);

        tuple<int, int> getSensorsQuantity();
        void setSensorsQuantity(tuple<int, int> sensorsQuantity);
        int getForestThreadsQuantity();
        void setForestThreadsQuantity(int forestThreadsQuantity);
        int getSensorThreadsQuantity();
        void setSensorThreadsQuantity(int sensorThreadsQuantity);

        shared_ptr<atomic<int>> getForestThreadsCounter();
        void setForestThreadsCounter(shared_ptr<atomic<int>> forestThreadsCounter);
        shared_ptr<atomic<int>> getSensorThreadsCounter();
        void setSensorThreadsCounter(shared_ptr<atomic<int>> sensorThreadsCounter);

        shared_ptr<deque<char>> getForestArea();
        void setForestArea(shared_ptr<deque<char>> forestArea);
        shared_ptr<deque<shared_ptr<Alert>>> getAlerts();
        void setAlerts(shared_ptr<deque<shared_ptr<Alert>>> alerts);
        deque<shared_ptr<Sensor>> getSensors();
        void setSensors(deque<shared_ptr<Sensor>> sensors);
        
};

#endif