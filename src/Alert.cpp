#include "Alert.hpp"
using namespace std;

Alert::Alert(){
    sync = make_shared<Sync>();
    alertSync = make_shared<AlertSync>();

    nowDate = "01/01/1970 00:00:00";
    threadId = "";
    position = make_tuple(0,0);
    indexArea = 0;

    trackPath = deque<tuple<int, int>>();
    isAlertInBorder = false;
}

void Alert::fetchNowDate(){
    chrono::system_clock::time_point now;
    time_t time;
    tm currentDate{};
    stringstream nowDate;

    now = chrono::system_clock::now();
    time = chrono::system_clock::to_time_t(now);
    currentDate = *localtime(&time);

    nowDate << put_time(&currentDate, "%d/%m/%Y - %H:%M:%S");
    this->nowDate = nowDate.str();
}

shared_ptr<Sync> Alert::getSync(){
    return sync;
}
void Alert::setSync(shared_ptr<Sync> sync){
    this->sync = sync;
}

shared_ptr<AlertSync> Alert::getAlertSync(){
    return alertSync;
}
void Alert::setAlertSync(shared_ptr<AlertSync> alertSync){
    this->alertSync = alertSync;
}

string Alert::getNowDate(){
    return nowDate;
}
void Alert::setNowDate(string nowDate){
    this->nowDate = nowDate;
}

string Alert::getThreadId(){
    return threadId;
}
void Alert::setThreadId(string threadId){
    this->threadId = threadId;
}

tuple<int, int> Alert::getPosition(){
    return position;
}
void Alert::setPosition(tuple<int, int> position){
    this->position = position;
}

int Alert::getIndexArea(){
    return indexArea;
}
void Alert::setIndexArea(int indexArea){
    this->indexArea = indexArea;
}

deque<tuple<int, int>> Alert::getTrackPath(){
    return trackPath;
}
void Alert::setTrackPath(deque<tuple<int, int>> trackPath){
    this->trackPath = trackPath;
}
void Alert::insertTrackPath(tuple<int, int> path){
    trackPath.push_back(path);
}

bool Alert::getIsAlertInBorder(){
    return isAlertInBorder;
}
void Alert::setIsAlertInBorder(bool isAlertInBorder){
    this->isAlertInBorder = isAlertInBorder;
}