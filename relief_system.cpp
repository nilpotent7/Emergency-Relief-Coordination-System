#include <iostream>
#include <string>
#include <ctime>
using namespace std;

const int MAX_FAMILIES_PER_CENTER = 100;
const int MAX_TRANSACTIONS_PER_CENTER = 100;

struct Supplies {
    int food;
    int water;
    int medicine;
};

enum RequestStatus {
    Pending, Urgent, Resolved, Denied
};

struct Transaction {
    string ID; // Denoted by TNNN
    
    // Pointer isn't used since a transaction could either be to a family or a center
    string toID;
    string fromID;

    Supplies suppliesAmount;
    time_t timestamp;
};

struct Family {
    string ID; // Denoted by FNNN

    string headCNIC; // unique key
    int size;
    
    Center* assignedCenter;
    Supplies stock;
};

struct Center {
    string ID; // Denoted by CNNN

    Supplies stock;
    Family* assignedFamilies[MAX_FAMILIES_PER_CENTER];
    Transaction* distributions[MAX_TRANSACTIONS_PER_CENTER];
};


struct ReliefRequest {
    string ID; // Denoted by RNNN

    RequestStatus status;
    time_t requestedAt;
    
    Family* requstedBy;
    Supplies requestedAmount;
    time_t neededBy;

    // null until resolved
    // maybe use a union here
    time_t resolvedAt;
    Transaction* resolvedTransaction;
};


struct ResupplyRequest {
    string ID; // Denoted by SNNN
    RequestStatus status;
    time_t requestedAt;
    
    Center* requstedBy;
    Supplies requestedAmount;
    time_t neededBy;

    // null until resolved
    // maybe use a union here
    time_t resolvedAt;
    Transaction* resolvedTransaction;
};

