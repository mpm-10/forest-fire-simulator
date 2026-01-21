#include "Sensor.hpp"
#include <iostream>
using namespace std;

Sensor::Sensor(){
    sync = make_shared<Sync>();
    sensorSync = make_shared<SensorSync>();
    forestSync = make_shared<ForestSync>();
    
    position = make_tuple(0,0);
    indexArea = 0;
    adjacentSensors = deque<tuple<int, int>>();
    sensors = deque<shared_ptr<Sensor>>();
    isAdjacentSensors = false;
    isBorder = false;
    isActive = true;

    alerts = make_shared<deque<shared_ptr<Alert>>>();
    alertsUpPool = make_shared<deque<shared_ptr<Alert>>>();
    alertsLeftPool = make_shared<deque<shared_ptr<Alert>>>();
    alertsRightPool = make_shared<deque<shared_ptr<Alert>>>();
    alertsDownPool = make_shared<deque<shared_ptr<Alert>>>();

    forestAlerts = make_shared<deque<shared_ptr<Alert>>>();
    forestArea = make_shared<deque<char>>();
}

void Sensor::buildAdjacencies(){
    int displacementX, displacementY, positionX, positionY;
    deque<shared_ptr<Sensor>> adjacencies;

    adjacencies = deque<shared_ptr<Sensor>>();
    for (tuple t : adjacentSensors){
        displacementX = get<0>(t);
        displacementY = get<1>(t);

        for (shared_ptr<Sensor>& s : sensors) {
            positionX = get<0>(s->getPosition());
            positionY = get<1>(s->getPosition());

            if (displacementX != positionX){
                continue;
            } else if (displacementY != positionY){
                continue;
            }
            
            adjacencies.push_back(s);
        }
    }

    sensors = deque<shared_ptr<Sensor>>();
    sensors = adjacencies;
    isAdjacentSensors = true;
}

void Sensor::checkFireOutbreaks(int threadsQuantity){
    int idx, positionX, positionY, verifyThread, forestSize;
    string threadId;
    stringstream thread;
    char currentChar;
    bool isOutbreakExists;
    tuple<int, int> adjacentPosition;
    deque<bool> isAlertExists;
    shared_ptr<Alert> alert;
    deque<tuple<int, tuple<int, int>>> adjacentNodes;

    thread << this_thread::get_id();
    threadId = thread.str();

    {
        lock_guard<mutex> lock(forestSync->forestArea);
        forestSize = forestArea->size();
    }

    isAlertExists = {false, false, false, false, false, false, false, false, false};
    adjacentNodes.push_back(make_tuple(-4, make_tuple(-1, -1)));
    adjacentNodes.push_back(make_tuple(-3, make_tuple(-1, 0)));
    adjacentNodes.push_back(make_tuple(-2, make_tuple(-1, 1)));
    adjacentNodes.push_back(make_tuple(-1, make_tuple(0, -1)));
    adjacentNodes.push_back(make_tuple(1, make_tuple(0, 1)));
    adjacentNodes.push_back(make_tuple(2, make_tuple(1, -1)));
    adjacentNodes.push_back(make_tuple(3, make_tuple(1, 0)));
    adjacentNodes.push_back(make_tuple(4, make_tuple(1, 1)));
    
    verifyThread = threadCounter->fetch_add(1) + 1;
    if (verifyThread == threadsQuantity){ sync->isSensorThreadsRunning.notify_all(); }

    while (1){
        this_thread::sleep_for(chrono::milliseconds(env.checkFireOutbreaksDelay));

        {
            lock_guard<mutex> lock(forestSync->forestArea);
            if (indexArea >= 0 && indexArea < int(forestArea->size())){
                currentChar = forestArea->at(indexArea);
            } else { break; }
        }

        if (currentChar == '@') {
            {
                lock_guard<mutex> lock(forestSync->forestArea);
                forestArea->at(indexArea) = '@';
            }
            this_thread::sleep_for(chrono::milliseconds(env.sensorBurnedOutDelay));
            isAlertExists.at(4) = true;
            this->setIsActive(false);
            {
                lock_guard<mutex> lock(forestSync->forestArea);
                forestArea->at(indexArea) = 'X';
            }
            break;
        }
        
        for (const auto& node : adjacentNodes){
            isOutbreakExists = false;
            idx = indexArea + get<0>(node);
            adjacentPosition = get<1>(node);

            if (idx < 0 || idx >= forestSize) { continue; }

            positionX = get<0>(position) + get<0>(adjacentPosition);
            positionY = get<1>(position) + get<1>(adjacentPosition);

            {
                lock_guard<mutex> lock(forestSync->forestArea);
                if (idx >= 0 && idx < int(forestArea->size())){
                    currentChar = forestArea->at(idx);
                } else { continue; }

                if (isAlertExists.at(idx % 9) == true && forestArea->at(idx) == '-'){
                    isAlertExists.at(idx % 9) = false;
                }
                if (currentChar != '@'){
                    continue;
                }

                for (shared_ptr<Alert>& a : *alerts){
                    if (a->getIndexArea() == idx) {
                        isOutbreakExists = true;
                        break;
                    }
                }
            }
            if (isOutbreakExists) { continue; }
            
            if (!isAlertExists.at(idx % 9)){
                alert = make_shared<Alert>();

                alert->fetchNowDate();
                alert->setThreadId(threadId);
                alert->setPosition(make_tuple(positionX, positionY));
                alert->setIndexArea(idx);
                alert->insertTrackPath(position);

                {
                    lock_guard<mutex> lock(sensorSync->alerts);
                    this->insertAlert(alert);
                }
                isAlertExists.at(idx % 9) = true;
            } 
        }
    }
}

void Sensor::checkAlerts(int threadsQuantity){
    int verifyThread, pool;
    shared_ptr<Alert> alert, copyAlert, storedAlert;
    shared_ptr<Alert> alertUp, alertLeft, alertRight, alertDown;
    bool isSensorInPath, hasAlert;
    deque<shared_ptr<Sensor>> buffer;
    deque<shared_ptr<Alert>> alertsPool;
    shared_ptr<AlertSync> alertMtx;

    alert = make_shared<Alert>();
    copyAlert = make_shared<Alert>();
    alertUp = make_shared<Alert>();
    alertLeft = make_shared<Alert>();
    alertRight = make_shared<Alert>();
    alertDown = make_shared<Alert>();

    verifyThread = threadCounter->fetch_add(1) + 1;
    if (verifyThread == threadsQuantity){ sync->isSensorThreadsRunning.notify_all(); }

    while (1){
        this_thread::sleep_for(chrono::milliseconds(env.checkSensorAlertsDelay));
        alertsPool.clear();

        hasAlert = false;
        {
            lock_guard<mutex> lock(sensorSync->alerts);
            if (!alerts->empty()){
                alert = alerts->front();
                alertsPool.push_back(alert);
                alerts->pop_front();
                if(!hasAlert) { hasAlert = true; }
            }
        }
        {
            lock_guard<mutex> lock(getAlertsPoolMtx(0));
            if (!alertsUpPool->empty()){
                alertUp = alertsUpPool->front();
                alertsPool.push_back(alertUp);
                alertsUpPool->pop_front();
                if(!hasAlert) { hasAlert = true; }
            }
        }
        {
            lock_guard<mutex> lock(getAlertsPoolMtx(1));
            if (!alertsLeftPool->empty()){
                alertLeft = alertsLeftPool->front();
                alertsPool.push_back(alertLeft);
                alertsLeftPool->pop_front();
                if(!hasAlert) { hasAlert = true; }
            }
        }
        {
            lock_guard<mutex> lock(getAlertsPoolMtx(2));
            if (!alertsRightPool->empty()){
                alertRight = alertsRightPool->front();
                alertsPool.push_back(alertRight);
                alertsRightPool->pop_front();
                if(!hasAlert) { hasAlert = true; }
            }
        }
        {
            lock_guard<mutex> lock(getAlertsPoolMtx(3));
            if (!alertsDownPool->empty()){
                alertDown = alertsDownPool->front();
                alertsPool.push_back(alertDown);
                alertsDownPool->pop_front();
                if(!hasAlert) { hasAlert = true; }
            }
        }
        if (!hasAlert){ continue; }

        storedAlert = alertsPool.front();
        alertsPool.pop_front();

        for (auto it = alertsPool.begin(); it != alertsPool.end();){
            if ((*it)->getNowDate() == alert->getNowDate()) {
                it = alertsPool.erase(it);
            } else { it++; }
        }
        
        if (isBorder){
            {
                {
                    alertMtx = storedAlert->getAlertSync();
                    lock_guard<mutex> lock(alertMtx->isAlertInBorder);
                    
                    if (!storedAlert->getIsAlertInBorder()){
                        storedAlert->setIsAlertInBorder(true);
                        {
                            lock_guard<mutex> lock(forestSync->alerts);
                            this->insertForestAlert(storedAlert);
                        }
                    }
                }
                
            }
            continue;
        }

        {
            lock_guard<mutex> lock(sensorSync->sensors);
            buffer = sensors;
        }

        pool = 0;
        for (shared_ptr<Sensor> s : buffer){
            isSensorInPath = false;
            if (!s) { continue; }
            
            for (const tuple<int, int>& t : storedAlert->getTrackPath()){
                if (t == s->getPosition()){
                    isSensorInPath = true;
                    break;
                }
            }
            if (isSensorInPath){ continue; }

            copyAlert = storedAlert;
            copyAlert->insertTrackPath(s->getPosition());

            {
                alertMtx = storedAlert->getAlertSync();
                lock_guard<mutex> lock(alertMtx->isAlertInBorder);
                if (copyAlert->getIsAlertInBorder()){ continue; }
            }
            
            {
                lock_guard<mutex> lock(s->getAlertsPoolMtx(pool));
                s->getAlertsPool(pool)->push_back(copyAlert);
            }
            if (s->getIsBorder()) { break; }
            pool++;
        }
    }
}

void Sensor::checkHealthSensors(int threadsQuantity){
    int verifyThread;
    deque<shared_ptr<Sensor>> buffer;

    verifyThread = threadCounter->fetch_add(1) + 1;
    if (verifyThread == threadsQuantity){ sync->isSensorThreadsRunning.notify_all(); }

    while (1){
        this_thread::sleep_for(chrono::milliseconds(env.checkAdjacentHealthSensorsDelay));

        {
            lock_guard<mutex> lock(sensorSync->sensors);
            buffer = sensors;
        }

        for (auto it = buffer.begin(); it != buffer.end();){
            if (!(*it)) {
                it = buffer.erase(it);
                continue;
            } else { it++; }
        }

        {
            lock_guard<mutex> lock(sensorSync->sensors);
            sensors = buffer;
        }
    }
}

shared_ptr<Sync> Sensor::getSync(){
    return sync;
}
void Sensor::setSync(shared_ptr<Sync> sync){
    this->sync = sync;
}

shared_ptr<SensorSync> Sensor::getSensorSync(){
    return sensorSync;
}
void Sensor::setSensorSync(shared_ptr<SensorSync> sensorSync){
    this->sensorSync = sensorSync;
}

shared_ptr<ForestSync> Sensor::getForestSync(){
    return forestSync;
}
void Sensor::setForestSync(shared_ptr<ForestSync> forestSync){
    this->forestSync = forestSync;
}

shared_ptr<deque<shared_ptr<Alert>>>& Sensor::getAlertsPool(int pool){
    switch (pool) {
        case 0: return alertsUpPool;
        case 1: return alertsLeftPool;
        case 2: return alertsRightPool;
        case 3: return alertsDownPool;
    }
    return alerts;
}
mutex& Sensor::getAlertsPoolMtx(int pool){
    switch (pool) {
        case 0: return sensorSync->alertsUp;
        case 1: return sensorSync->alertsLeft;
        case 2: return sensorSync->alertsRight;
        case 3: return sensorSync->alertsDown;
    }
    return sensorSync->alerts;
}

tuple<int, int> Sensor::getPosition(){
    return position;
}
void Sensor::setPosition(tuple<int, int> position){
    this->position = position;
}

int Sensor::getIndexArea(){
    return indexArea;
}
void Sensor::setIndexArea(int indexArea){
    this->indexArea = indexArea;
}

deque<tuple<int, int>> Sensor::getAdjacentSensors(){
    return adjacentSensors;
}
void Sensor::setAdjacentSensors(deque<tuple<int, int>> adjacentSensors){
    this->adjacentSensors = adjacentSensors;
}
void Sensor::insertAdjacentSensor(tuple<int, int> adjacentSensor){
    adjacentSensors.push_back(adjacentSensor);
}

deque<shared_ptr<Sensor>> Sensor::getSensors(){
    if (!isAdjacentSensors){
        return deque<shared_ptr<Sensor>>();
    }
    return sensors;
}
void Sensor::setSensors(deque<shared_ptr<Sensor>> sensors){
    this->sensors = sensors;
}

shared_ptr<atomic<int>> Sensor::getThreadCounter(){
    return threadCounter;
}
void Sensor::setThreadCounter(shared_ptr<atomic<int>> threadCounter){
    this->threadCounter = threadCounter;
}

bool Sensor::getIsAdjacentSensors(){
    return isAdjacentSensors;
}
void Sensor::setIsAdjacentSensors(bool isAdjacentSensors){
    this->isAdjacentSensors = isAdjacentSensors;
}

bool Sensor::getIsBorder(){
    return isBorder;
}
void Sensor::setIsBorder(bool isBorder){
    this->isBorder = isBorder;
}

bool Sensor::getIsActive(){
    return isActive;
}
void Sensor::setIsActive(bool isActive){
    this->isActive = isActive;
}

shared_ptr<deque<shared_ptr<Alert>>> Sensor::getAlerts(){
    return alerts;
}
void Sensor::setAlerts(shared_ptr<deque<shared_ptr<Alert>>> alerts) {
    this->alerts = alerts;
}
void Sensor::insertAlert(shared_ptr<Alert> alert){
    alerts->push_back(alert);
}

shared_ptr<deque<shared_ptr<Alert>>> Sensor::getForestAlerts(){
    return forestAlerts;
}
void Sensor::setForestAlerts(shared_ptr<deque<shared_ptr<Alert>>> forestAlerts){
    this->forestAlerts = forestAlerts;
}
void Sensor::insertForestAlert(shared_ptr<Alert> forestAlert){
    forestAlerts->push_back(forestAlert);
}

shared_ptr<deque<char>> Sensor::getForestArea(){
    return forestArea;
}
void Sensor::setForestArea(shared_ptr<deque<char>> forestArea){
    this->forestArea = forestArea;
}