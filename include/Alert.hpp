#ifndef ALERT_HPP
#define ALERT_HPP

#include <deque>
#include <tuple>
#include <mutex>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <thread>
#include <memory>
#include "utils/Sync.hpp"
#include "utils/EnvironmentVariables.hpp"
using namespace std;

class Alert {
    private:
        shared_ptr<Sync> sync;
        shared_ptr<AlertSync> alertSync;

        string nowDate;
        string threadId;
        tuple<int, int> position;
        int indexArea;

        deque<tuple<int, int>> trackPath;
        bool isAlertInBorder;

    public:
        Alert();
        void fetchNowDate();

        shared_ptr<Sync> getSync();
        void setSync(shared_ptr<Sync> sync);
        shared_ptr<AlertSync> getAlertSync();
        void setAlertSync(shared_ptr<AlertSync> alertSync);

        string getNowDate();
        void setNowDate(string nowDate);
        string getThreadId();
        void setThreadId(string threadId);
        tuple<int, int> getPosition();
        void setPosition(tuple<int, int> position);
        int getIndexArea();
        void setIndexArea(int indexArea);
        
        deque<tuple<int, int>> getTrackPath();
        void setTrackPath(deque<tuple<int, int>> path);
        void insertTrackPath(tuple<int, int> path);
        bool getIsAlertInBorder();
        void setIsAlertInBorder(bool isAlertInBorder);
        
};

#endif