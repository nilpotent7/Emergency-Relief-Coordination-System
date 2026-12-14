#include <iostream>
#include <ctime>
using namespace std;

const int MAX_FAMILIES_PER_CENTER = 20;

struct Transaction {
    int ID;
    int toID;
    int fromID;
    Supplies suppliesAmount;
    time_t timestamp;
};

struct Supplies {
    int food;
    int water;
    int medicine;
};

struct Family {
    int ID;
    int size;
    string contact;
    
    Center* assignedCenter;
    Supplies stock;
};

struct Center {
    int ID;
    Family* assignedFamilies[MAX_FAMILIES_PER_CENTER];
    Supplies stock;
    Transaction* distributions[];
};
