#ifndef SYNC_HPP
#define SYNC_HPP

#include <mutex>
#include <condition_variable>
using namespace std;

struct Sync{
    mutex forest;
    mutex sensor;
    condition_variable isForestThreadsRunning;
    condition_variable isSensorThreadsRunning;
};

struct ForestSync{
    mutex forestArea;
    mutex sensors;
    mutex alerts;
};

struct SensorSync{
    mutex forestArea;
    mutex forestAlerts;
    mutex sensors;
    mutex alerts;
    mutex alertsUp;
    mutex alertsLeft;
    mutex alertsRight;
    mutex alertsDown;
};

struct AlertSync{
    mutex isAlertInBorder;
};

#endif
