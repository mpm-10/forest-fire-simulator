#ifndef SENSOR_HPP
#define SENSOR_HPP

#include <deque>
#include <tuple>
#include <thread>
#include <mutex>
#include <atomic>
#include <memory>
#include "Alert.hpp"
#include "utils/Sync.hpp"
#include "utils/EnvironmentVariables.hpp"
using namespace std;

class Sensor {
    private:
        shared_ptr<Sync> sync;
        shared_ptr<SensorSync> sensorSync;
        shared_ptr<ForestSync> forestSync;
        
        tuple<int, int> position;
        int indexArea;
        deque<tuple<int, int>> adjacentSensors;
        deque<shared_ptr<Sensor>> sensors;
        shared_ptr<atomic<int>> threadCounter;
        bool isActive;
        bool isAdjacentSensors;
        bool isBorder;

        shared_ptr<deque<shared_ptr<Alert>>> alerts;
        shared_ptr<deque<shared_ptr<Alert>>> alertsUpPool;
        shared_ptr<deque<shared_ptr<Alert>>> alertsLeftPool;
        shared_ptr<deque<shared_ptr<Alert>>> alertsRightPool;
        shared_ptr<deque<shared_ptr<Alert>>> alertsDownPool;

        shared_ptr<deque<shared_ptr<Alert>>> forestAlerts;
        shared_ptr<deque<char>> forestArea;

    public:
        Sensor();
        void buildAdjacencies();
        void checkFireOutbreaks(int threadsQuantity);
        void checkAlerts(int threadsQuantity);
        void checkHealthSensors(int threadsQuantity);

        shared_ptr<Sync> getSync();
        void setSync(shared_ptr<Sync> sync);
        shared_ptr<SensorSync> getSensorSync();
        void setSensorSync(shared_ptr<SensorSync> sensorSync);
        shared_ptr<ForestSync> getForestSync();
        void setForestSync(shared_ptr<ForestSync> forestSync);
        shared_ptr<deque<shared_ptr<Alert>>>& getAlertsPool(int pool);
        mutex& getAlertsPoolMtx(int pool);

        tuple<int, int> getPosition();
        void setPosition(tuple<int, int> position);
        int getIndexArea();
        void setIndexArea(int indexArea);
        deque<tuple<int, int>> getAdjacentSensors();
        void setAdjacentSensors(deque<tuple<int, int>> adjacentSensors);
        void insertAdjacentSensor(tuple<int, int> adjacentSensor);
        deque<shared_ptr<Sensor>> getSensors();
        void setSensors(deque<shared_ptr<Sensor>> sensor);
        shared_ptr<atomic<int>> getThreadCounter();
        void setThreadCounter(shared_ptr<atomic<int>> threadCounter);
        bool getIsAdjacentSensors();
        void setIsAdjacentSensors(bool isAdjacentSensors);
        bool getIsBorder();
        void setIsBorder(bool isBorder);
        bool getIsActive();
        void setIsActive(bool isActive);

        shared_ptr<deque<shared_ptr<Alert>>> getAlerts();
        void setAlerts(shared_ptr<deque<shared_ptr<Alert>>> alerts);
        void insertAlert(shared_ptr<Alert> alert);
        shared_ptr<deque<shared_ptr<Alert>>> getForestAlerts();
        void setForestAlerts(shared_ptr<deque<shared_ptr<Alert>>> forestAlerts);
        void insertForestAlert(shared_ptr<Alert> forestAlert);
        shared_ptr<deque<char>> getForestArea();
        void setForestArea(shared_ptr<deque<char>> forestArea);
        
};

#endif