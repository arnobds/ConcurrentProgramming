#include <iostream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <vector>
#include <cstdlib>
#include <ctime>

using namespace std;
using namespace std::chrono;

class BathroomMonitor {
private:
    mutex mtx;
    condition_variable menCond, womenCond;
    int menInside = 0, womenInside = 0;
    int waitingMen = 0, waitingWomen = 0;
    bool turnForMen = true;

    long long currentTime() {
        return duration_cast<milliseconds>(system_clock::now().time_since_epoch()).count();
    }

public:
    void manEnter(int id) {
        unique_lock<mutex> lock(mtx);
        waitingMen++;
        cout << "[" << currentTime() << "] Man " << id << " wants to enter." << endl;
        while (womenInside > 0 || (!turnForMen && waitingWomen > 0)) {
            menCond.wait(lock);
        }
        waitingMen--;
        menInside++;
        cout << "[" << currentTime() << "] Man " << id << " enters. (menInside: " << menInside << ")" << endl;
    }

    void manExit(int id) {
        unique_lock<mutex> lock(mtx);
        menInside--;
        cout << "[" << currentTime() << "] Man " << id << " exits. (menInside: " << menInside << ")" << endl;
        if (menInside == 0) {
            turnForMen = false;
            if (waitingWomen > 0)
                womenCond.notify_all();
            else
                menCond.notify_all();
        }
    }

    void womanEnter(int id) {
        unique_lock<mutex> lock(mtx);
        waitingWomen++;
        cout << "[" << currentTime() << "] Woman " << id << " wants to enter." << endl;
        while (menInside > 0 || (turnForMen && waitingMen > 0)) {
            womenCond.wait(lock);
        }
        waitingWomen--;
        womenInside++;
        cout << "[" << currentTime() << "] Woman " << id << " enters. (womenInside: " << womenInside << ")" << endl;
    }

    void womanExit(int id) {
        unique_lock<mutex> lock(mtx);
        womenInside--;
        cout << "[" << currentTime() << "] Woman " << id << " exits. (womenInside: " << womenInside << ")" << endl;
        if (womenInside == 0) {
            turnForMen = true;
            if (waitingMen > 0)
                menCond.notify_all();
            else
                womenCond.notify_all();
        }
    }
};

BathroomMonitor bathroom;

void manThread(int id) {
    while (true) {
        this_thread::sleep_for(chrono::milliseconds((rand() % 3000) + 1000));
        bathroom.manEnter(id);
        this_thread::sleep_for(chrono::milliseconds((rand() % 5000) + 1000));
        bathroom.manExit(id);
    }
}

void womanThread(int id) {
    while (true) {
        this_thread::sleep_for(chrono::milliseconds((rand() % 3000) + 1000));
        bathroom.womanEnter(id);
        this_thread::sleep_for(chrono::milliseconds((rand() % 5000) + 1000));
        bathroom.womanExit(id);
    }
}

int main(int argc, char* argv[]) {
    srand(time(nullptr));
    int numPeople = 10; 
    if (argc > 1)
        numPeople = atoi(argv[1]);

    vector<thread> threads;
    for (int i = 0; i < numPeople; i++) {
        if (i % 2 == 0)
        threads.push_back(std::thread(manThread, i));
        else
            threads.push_back(thread(womanThread, i));
    }
    for (auto &t : threads) {
        t.join();
    }
    return 0;
}
