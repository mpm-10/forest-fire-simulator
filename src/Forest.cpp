#include "Forest.hpp"
using namespace std;

Forest::Forest(){
    sync = make_shared<Sync>();
    forestSync = make_shared<ForestSync>();

    sensorsQuantity = make_tuple(0, 0);
    forestThreadsQuantity = 0;
    sensorThreadsQuantity = 0;
    forestThreadsCounter = make_shared<atomic<int>>(0);
    sensorThreadsCounter = make_shared<atomic<int>>(0);

    forestArea = make_shared<deque<char>>();
    alerts = make_shared<deque<shared_ptr<Alert>>>();
    sensors = deque<shared_ptr<Sensor>>();

    checkFireOutbreaksActivities = deque<thread>();
    checkAlertsActivities = deque<thread>();
}

void Forest::init(){
    env.loadEnv();

    sensorsQuantity = make_tuple(env.sensorsPerLine, env.sensorsPerColumn);
    forestThreadsQuantity = 4;
    sensorThreadsQuantity = (get<0>(sensorsQuantity) * get<1>(sensorsQuantity)) * 3;

    buildForest();
    activateSensors();

    fireOutbreakActivity = thread(&Forest::fireOutbreak, this);
    checkAlertsActivity = thread(&Forest::checkAlerts, this);
    checkHealthSensorsActivity = thread(&Forest::checkHealthSensors, this);
    updateActivity = thread(&Forest::update, this);

    {
        unique_lock<mutex> lock(sync->forest);
        sync->isForestThreadsRunning.wait(lock, [this] {
            return forestThreadsCounter->load() == forestThreadsQuantity;
        });
    }

    fireOutbreakActivity.detach();
    checkAlertsActivity.detach();
    checkHealthSensorsActivity.detach();
    updateActivity.join();
}

void Forest::buildForest(){
    int M, N, i, j;
    int idx, positionX, positionY, displacementX, displacementY;
    shared_ptr<Sensor> sensor = make_shared<Sensor>();
    deque<tuple<int, int>> adjacentSensors;

    M = get<0>(this->getSensorsQuantity());
    N = get<1>(this->getSensorsQuantity());
    adjacentSensors.push_back(make_tuple(-1, 0));
    adjacentSensors.push_back(make_tuple(1, 0));
    adjacentSensors.push_back(make_tuple(0, -1));
    adjacentSensors.push_back(make_tuple(0, 1));

    for (i = 0; i < M * N; i++){
        for (j = 0; j < 9; j++){
            forestArea->push_back('-');
        }

        idx = (i * 9) + 4;
        forestArea->at(idx) = 'T';
        positionX = ((i / N) * 3 + 1);
        positionY = ((i % N) * 3 + 1);
        
        sensor = make_shared<Sensor>();
        sensor->setPosition(make_tuple(positionX, positionY));
        sensor->setForestArea(this->forestArea);
        sensor->setForestAlerts(this->alerts);
        sensor->setIndexArea(idx);

        for (tuple t : adjacentSensors){
            displacementX = positionX + get<0>(t) * 3;
            displacementY = positionY + get<1>(t) * 3;

            if (displacementX < 0 || displacementX >= (N * 3)){
                if (!sensor->getIsBorder()) { sensor->setIsBorder(true); }
                continue;
            } else if (displacementY < 0 || displacementY >= (M * 3)) {
                if (!sensor->getIsBorder()) { sensor->setIsBorder(true); }
                continue;
            }

            sensor->insertAdjacentSensor(make_tuple(displacementX, displacementY));
        }
        sensors.push_back(sensor);
    }
}

void Forest::activateSensors(){
    for (shared_ptr<Sensor>& s : sensors){
        s->setSensors(this->getSensors());
        s->setThreadCounter(this->getSensorThreadsCounter());
        s->setSync(this->getSync());
        s->setForestSync(this->getForestSync());
        s->buildAdjacencies();
        
        checkFireOutbreaksActivities.emplace_back(&Sensor::checkFireOutbreaks, s, sensorThreadsQuantity);
        checkAlertsActivities.emplace_back(&Sensor::checkAlerts, s, sensorThreadsQuantity);
        checkHealthSensorsActivities.emplace_back(&Sensor::checkHealthSensors, s, sensorThreadsQuantity);
    }

    {
        unique_lock<mutex> lock(sync->sensor);
        sync->isSensorThreadsRunning.wait(lock, [this] {
            return sensorThreadsCounter->load() == sensorThreadsQuantity;
        });
    }
    
    for (thread& activity : checkFireOutbreaksActivities){
        activity.detach();
    }
    for (thread& activity : checkAlertsActivities){
        activity.detach();
    }
}

void Forest::update(){
    int M, N, i, j, idx, verifyThread;
    deque<char>::const_iterator start;
    string line, buffer;

    M = get<0>(this->getSensorsQuantity());
    N = get<1>(this->getSensorsQuantity());

    verifyThread = forestThreadsCounter->fetch_add(1) + 1;
    if (verifyThread == forestThreadsQuantity){ sync->isForestThreadsRunning.notify_all(); }

    while (1){
        this_thread::sleep_for(chrono::milliseconds(env.updateDelay));
        {
            lock_guard<mutex> lock(forestSync->forestArea);
            start = forestArea->begin();
        }

        cout << clearTerminal;
        for (i = 0; i < M; i++){
            buffer = "";
            line = string(start + (N * 9 * i), start + (N * 9 * (i + 1)));
            for (j = 0; j < N * 3; j++){
                idx = ((j % N) * 9) + ((j / N) * 3);
                buffer.append(line.substr(idx, 3));
                if ((j + 1) % N == 0) { buffer.append("\n"); }
            }

            for (char c : buffer){
                switch (c){
                    case '-':
                        cout << blackColor << " " << c << " " << resetColor;
                        break;
                    case 'T':
                        cout << blackColor << " " << c << " " << resetColor;
                        break;
                    case '@':
                        cout << redColor << " " << c << " " << resetColor;
                        break;
                    case 'X':
                        cout << redColor << " " << c << " " << resetColor;
                        break;
                    case '\n':
                        cout << endl;
                    default:
                        break;
                }
            }
        }
    }
}

void Forest::fireOutbreak(){
    int M, N, idx, verifyThread;
    unsigned seed;

    M = get<0>(this->getSensorsQuantity());
    N = get<1>(this->getSensorsQuantity());
    seed = chrono::system_clock::now().time_since_epoch().count();
    mt19937 gen(seed);
    uniform_int_distribution<int> position(0, M * N * 9 - 1);

    verifyThread = forestThreadsCounter->fetch_add(1) + 1;
    if (verifyThread == forestThreadsQuantity){ sync->isForestThreadsRunning.notify_all(); }
    
    while (1){
        this_thread::sleep_for(chrono::milliseconds(env.fireOutbreakDelay));
        lock_guard<mutex> lock(forestSync->forestArea);
        idx = position(gen);
        if (idx >= 0 && idx < int(forestArea->size())){
            if (forestArea->at(idx) != 'X'){ forestArea->at(idx) = '@'; }
        }
    }
}

void Forest::fireman(shared_ptr<Alert> alert){
    int positionX, positionY, indexArea;
    string threadId, nowDate, outputFile;
    stringstream thread, output;
    ofstream file;
    tuple<int, int> position;

    threadId = alert->getThreadId();
    nowDate = alert->getNowDate();
    position = alert->getPosition();
    indexArea = alert->getIndexArea();
    outputFile = string("outbreaks.log");
    {
        lock_guard<mutex> lock(forestSync->forestArea);
        if (indexArea >= 0 && indexArea < int(forestArea->size())){
            forestArea->at(indexArea) = '-';
        }
    }
    
    positionX = get<0>(position);
    positionY = get<1>(position);
    thread << threadId;

    output << "[ " + nowDate + " ] ";
    output << "Thread: " + thread.str() + " - ";
    output << "Position (x, y) -> ";
    output << "(" + to_string(positionX) + ", ";
    output << to_string(positionY) + ") " + "- ";
    output << "Generated by Index Area " + to_string(indexArea) + "\n";

    file = ofstream(outputFile, ios_base::app);
    file << output.str();
    file.close();
}

void Forest::checkAlerts(){
    int verifyThread;
    shared_ptr<Alert> alert, storedAlert;
    bool hasAlert;
    deque<Alert> processedAlerts;

    alert = make_shared<Alert>();
    storedAlert = make_shared<Alert>();
    hasAlert = false;
    processedAlerts = deque<Alert>();

    verifyThread = forestThreadsCounter->fetch_add(1) + 1;
    if (verifyThread == forestThreadsQuantity){ sync->isForestThreadsRunning.notify_all(); }

    while (1){
        this_thread::sleep_for(chrono::milliseconds(env.checkForestAlertsDelay));
        
        hasAlert = false;
        {
            lock_guard<mutex> lock(forestSync->alerts);
            if (!alerts->empty()){
                alert = alerts->front();
                alerts->pop_front();
                hasAlert = true;
            }
            if (!hasAlert){ continue; }
        }
        {
            lock_guard<mutex> lock(forestSync->alerts);
            for (auto it = alerts->begin(); it != alerts->end();){
                if ((*it)->getNowDate() == alert->getNowDate()) {
                    it = alerts->erase(it);
                } else { it++; }
            }
        }
        fireman(alert);
    }
}

void Forest::checkHealthSensors(){
    int verifyThread;
    deque<shared_ptr<Sensor>> buffer;

    verifyThread = forestThreadsCounter->fetch_add(1) + 1;
    if (verifyThread == forestThreadsQuantity){ sync->isForestThreadsRunning.notify_all(); }

    while (1){
        this_thread::sleep_for(chrono::milliseconds(env.checkForestHealthSensorsDelay));

        {
            lock_guard<mutex> lock(forestSync->sensors);
            buffer = sensors;
        }

        for (auto it = buffer.begin(); it != buffer.end();){
            if (!(*it)) { continue; }
            if (!(*it)->getIsActive()) {
                (*it).reset();
                it = buffer.erase(it);
            } else { it++; }
        }

        {
            lock_guard<mutex> lock(forestSync->sensors);
            sensors = buffer;
        }
    }
}

shared_ptr<Sync> Forest::getSync(){
    return sync;
}
void Forest::setSync(shared_ptr<Sync> sync){
    this->sync = sync;
}

shared_ptr<ForestSync> Forest::getForestSync(){
    return forestSync;
}
void Forest::setForestSync(shared_ptr<ForestSync> forestSync){
    this->forestSync = forestSync;
}

tuple<int, int> Forest::getSensorsQuantity(){
    return sensorsQuantity;
}
void Forest::setSensorsQuantity(tuple<int, int> sensorsQuantity){
    this->sensorsQuantity = sensorsQuantity;
}

int Forest::getForestThreadsQuantity(){
    return forestThreadsQuantity;
}
void Forest::setForestThreadsQuantity(int forestThreadsQuantity){
    this->forestThreadsQuantity = forestThreadsQuantity;
}

int Forest::getSensorThreadsQuantity(){
    return sensorThreadsQuantity;
}
void Forest::setSensorThreadsQuantity(int sensorThreadsQuantity){
    this->sensorThreadsQuantity = sensorThreadsQuantity;
}

shared_ptr<atomic<int>> Forest::getForestThreadsCounter(){
    return forestThreadsCounter;
}
void Forest::setForestThreadsCounter(shared_ptr<atomic<int>> forestThreadsCounter){
    this->forestThreadsCounter = forestThreadsCounter;
}

shared_ptr<atomic<int>> Forest::getSensorThreadsCounter(){
    return sensorThreadsCounter;
}
void Forest::setSensorThreadsCounter(shared_ptr<atomic<int>> sensorThreadsCounter){
    this->sensorThreadsCounter = sensorThreadsCounter;
}

shared_ptr<deque<char>> Forest::getForestArea(){
    return forestArea;
}
void Forest::setForestArea(shared_ptr<deque<char>> forestArea){
    this->forestArea = forestArea;
}

shared_ptr<deque<shared_ptr<Alert>>> Forest::getAlerts(){
    return alerts;
}
void Forest::setAlerts(shared_ptr<deque<shared_ptr<Alert>>> alerts){
    this->alerts = alerts;
}

deque<shared_ptr<Sensor>> Forest::getSensors(){
    return sensors;
}
void Forest::setSensors(deque<shared_ptr<Sensor>> sensors){
    this->sensors = sensors;
}

