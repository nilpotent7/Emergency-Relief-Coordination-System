#include <iostream>
#include <string>
#include <iomanip>
#include <fstream>
#include <ctime>
using namespace std;

const int MAX_TRANSACTIONS = 100;
const int MAX_FAMILIES = 100;
const int MAX_CENTERS = 100;

const int MAX_REQUESTS = 100;

const int MAX_FAMILIES_PER_CENTER = 10;
const int MAX_TRANSACTIONS_PER_CENTER = 10;

// urgency weights per supply, sorted by importance
const int WATER_WEIGHT = 5;
const int MEDICINE_WEIGHT = 3;
const int FOOD_WEIGHT = 1;

// minimum stock amounts a center should hold, before an alert is raised
const int MIN_WATER_STOCK = 100;
const int MIN_MEDICINE_STOCK = 20;
const int MIN_FOOD_STOCK = 50;

struct Center; // declared ahead, since Family points to a Center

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
    
    Center* assignedCenter; // no need to save, one way link is enough
    Supplies stock;
};

struct Center {
    string ID; // Denoted by CNNN

    Supplies stock;

    int familyCount = 0;
    Family* assignedFamilies[MAX_FAMILIES_PER_CENTER];
    
    int distributionCount = 0;
    Transaction* distributions[MAX_TRANSACTIONS_PER_CENTER];
};


enum RequestTargetType {
    CenterTarget, FamilyTarget
};

union Target {
    Center* family;
    Family* center;
};


struct TransactionRequest {
    string ID; // Denoted by RNNN

    RequestStatus status;
    time_t requestedAt;
    time_t neededBy;
    
    RequestTargetType requestedBy;
    Target target;
    Supplies requestedAmount;

    // null until resolved
    // maybe use a union here
    time_t resolvedAt;
    Transaction* resolvedTransaction;
};


// Global Array Allocations with their respective size trackers
int transactionsCount = 0;
Transaction transactions[MAX_TRANSACTIONS];

int centerCount = 0;
Center centers[MAX_CENTERS];

int totalFamiliesCount = 0;
Family allFamilies[MAX_FAMILIES];

int requestCount = 0;
TransactionRequest requests[MAX_REQUESTS];

// =====================================================================
//                Helper Functions
// =====================================================================

Family* referenceFamilyByID(string ID)
{
    for(int i = 0; i < totalFamiliesCount; i++)
    {
        if(allFamilies[i].ID == ID)
        {
            return &allFamilies[i];
        }
    }
}

Transaction* referenceTransactionByID(string ID)
{
    for(int i = 0; i < transactionsCount; i++)
    {
        if(transactions[i].ID == ID)
        {
            return &transactions[i];
        }
    }
}

Center* referenceCenterByID(string ID)
{
    for(int i = 0; i < centerCount; i++)
    {
        if(centers[i].ID == ID)
        {
            return &centers[i];
        }
    }
}




// =====================================================================
//                File Handling
// =====================================================================

void LoadData() {
    ifstream fileToRead;

    fileToRead.open("data/transactions");
    fileToRead >> transactionsCount;
    for(int i = 0; i < transactionsCount; i++)
    {
        fileToRead >> transactions[i].ID;
        fileToRead >> transactions[i].toID;
        fileToRead >> transactions[i].fromID;
        fileToRead >> transactions[i].suppliesAmount.food >>
                      transactions[i].suppliesAmount.water >>
                      transactions[i].suppliesAmount.medicine;

    }
    fileToRead.close();


    fileToRead.open("data/families");
    fileToRead >> totalFamiliesCount;
    for(int i = 0; i < totalFamiliesCount; i++)
    {
        fileToRead >> allFamilies[i].ID;
        fileToRead >> allFamilies[i].headCNIC;
        fileToRead >> allFamilies[i].size;
        fileToRead >> allFamilies[i].stock.food >>
                      allFamilies[i].stock.water >>
                      allFamilies[i].stock.medicine;

    }
    fileToRead.close();

 
    fileToRead.open("data/centers");
    fileToRead >> centerCount;
    for(int i = 0; i < centerCount; i++)
    {
        fileToRead >> centers[i].ID;
        fileToRead >> centers[i].stock.food >>
                      centers[i].stock.water >>
                      centers[i].stock.medicine;


        string IDRead;

        // save assigned family IDs
        fileToRead >> centers[i].familyCount;
        for(int j = 0; j < centers[i].familyCount; j++)
        {
            fileToRead >> IDRead;
            centers[i].assignedFamilies[j] = referenceFamilyByID(IDRead);
            centers[i].assignedFamilies[j]->assignedCenter = &centers[i]; // relink the pointer
        }

        // save logged transaction IDs
        fileToRead >> centers[i].distributionCount;
        for(int j = 0; j < centers[i].distributionCount; j++)
        {
            fileToRead >> IDRead;
            centers[i].distributions[j] = referenceTransactionByID(IDRead);
        }

    }
    fileToRead.close();


    fileToRead.open("data/requests");
    fileToRead >> requestCount;
    for(int i = 0; i < requestCount; i++)
    {
        fileToRead >> requests[i].ID;

        int enumVal;
        fileToRead >> enumVal;
        requests[i].status = (RequestStatus)enumVal;

        fileToRead >> requests[i].requestedAt; 
        fileToRead >> requests[i].neededBy; 

        if(requests[i].requestedBy == FamilyTarget)
            fileToRead >> requests[i].target.family->ID;
        else fileToRead >> requests[i].target.center->ID;

        fileToRead >> requests[i].requestedAmount.food >>
                      requests[i].requestedAmount.water >>
                      requests[i].requestedAmount.medicine;


        fileToRead >> requests[i].resolvedAt;

        string IDRead;
        fileToRead >> IDRead;
        if(IDRead != "nullptr")
            requests[i].resolvedTransaction = referenceTransactionByID(IDRead);
        else requests[i].resolvedTransaction = nullptr;
    }
    fileToRead.close();
}

void SaveData() {
    ofstream fileToSave;

    fileToSave.open("data/transactions");
    fileToSave << transactionsCount << endl;
    for(int i = 0; i < transactionsCount; i++)
    {
        fileToSave << transactions[i].ID << endl;
        fileToSave << transactions[i].toID << endl;
        fileToSave << transactions[i].fromID << endl;
        fileToSave << transactions[i].suppliesAmount.food << " " << 
                      transactions[i].suppliesAmount.water << " " << 
                      transactions[i].suppliesAmount.medicine << endl;

    }
    fileToSave.close();


    fileToSave.open("data/families");
    fileToSave << totalFamiliesCount << endl;
    for(int i = 0; i < totalFamiliesCount; i++)
    {
        fileToSave << allFamilies[i].ID << endl;
        fileToSave << allFamilies[i].headCNIC << endl;
        fileToSave << allFamilies[i].size << endl;
        fileToSave << allFamilies[i].stock.food << " " << 
                      allFamilies[i].stock.water << " " << 
                      allFamilies[i].stock.medicine << endl;

    }
    fileToSave.close();

 
    fileToSave.open("data/centers");
    fileToSave << centerCount << endl;
    for(int i = 0; i < centerCount; i++)
    {
        fileToSave << centers[i].ID << endl;
        fileToSave << centers[i].stock.food << " " << 
                      centers[i].stock.water << " " << 
                      centers[i].stock.medicine << endl;

        // save assigned family IDs
        fileToSave << centers[i].familyCount << endl;
        for(int j = 0; j < centers[i].familyCount; j++)
            fileToSave << centers[i].assignedFamilies[j]->ID;

        // save logged transaction IDs
        fileToSave << centers[i].distributionCount << endl;
        for(int j = 0; j < centers[i].distributionCount; j++)
            fileToSave << centers[i].distributions[j]->ID;

    }
    fileToSave.close();


    fileToSave.open("data/requests");
    fileToSave << requestCount << endl;
    for(int i = 0; i < requestCount; i++)
    {
        fileToSave << requests[i].ID << endl;
        fileToSave << static_cast<int>(requests[i].status) << endl;
        fileToSave << requests[i].requestedAt << endl; 
        fileToSave << requests[i].neededBy << endl; 

        if(requests[i].requestedBy == FamilyTarget)
            fileToSave << requests[i].target.family->ID << endl;
        else fileToSave << requests[i].target.center->ID << endl;

        fileToSave << requests[i].requestedAmount.food << " " << 
                      requests[i].requestedAmount.water << " " << 
                      requests[i].requestedAmount.medicine << endl;


        fileToSave << requests[i].resolvedAt << endl; 
        if(requests[i].resolvedTransaction != nullptr)
            fileToSave << requests[i].resolvedTransaction->ID << endl;
        else fileToSave << "nullptr" << endl;
    }
    fileToSave.close();
}




// =====================================================================
//                Urgency Calculation
// =====================================================================

int weightedSupplies(Supplies supplies)
{
    return supplies.water*WATER_WEIGHT + supplies.medicine*MEDICINE_WEIGHT + supplies.food*FOOD_WEIGHT;
}

float centerSuppliesPerMember(Center* center)
{
    int totalSupplies = weightedSupplies(center->stock);
    int totalMembers = 0;

    for(int i = 0; i < center->familyCount; i++)
    {
        totalSupplies += weightedSupplies(center->assignedFamilies[i]->stock);
        totalMembers += center->assignedFamilies[i]->size;
    }

    if(totalMembers == 0)
        return -1; // no families assigned, so there is no demand

    return static_cast<float>(totalSupplies) / totalMembers;
}

Family* mostUrgentFamily()
{
    Family* mostUrgent = nullptr;
    float lowestSupplies = 0;

    for(int i = 0; i < totalFamiliesCount; i++)
    {
        float suppliesPerMember = weightedSupplies(allFamilies[i].stock) / static_cast<float>(allFamilies[i].size);
        if(mostUrgent == nullptr || suppliesPerMember < lowestSupplies)
        {
            mostUrgent = &allFamilies[i];
            lowestSupplies = suppliesPerMember;
        }
    }

    return mostUrgent; // nullptr when no family is registered
}

Center* mostUrgentCenter()
{
    Center* mostUrgent = nullptr;
    float lowestSupplies = 0;

    for(int i = 0; i < centerCount; i++)
    {
        float suppliesPerMember = centerSuppliesPerMember(&centers[i]);

        // centers without families are skipped
        if(suppliesPerMember != -1 && (mostUrgent == nullptr || suppliesPerMember < lowestSupplies))
        {
            mostUrgent = &centers[i];
            lowestSupplies = suppliesPerMember;
        }
    }

    return mostUrgent; // nullptr when no center has families
}




// =====================================================================
//                Functionality
// =====================================================================

void DisplayMenu() {
    cout << "==============================================\n";
    cout << "Option\tFunction\n";
    cout << "----------------------------------------------\n";
    cout << "1\tRegister Family\n";
    cout << "2\tDisplay Family\n";
    cout << "3\tChange Family's Center\n";
    cout << "----------------------------------------------\n";
    cout << "4\tRegister Center\n";
    cout << "5\tDisplay Center\n";
    cout << "----------------------------------------------\n";
    cout << "6\tInventory Overview\n";
    cout << "7\tRequests Overview\n";
    cout << "8\tFamilies Overview\n";
    cout << "9\tCenters Overview\n";
    cout << "----------------------------------------------\n";
    cout << "10\tView Families by Urgency\n";
    cout << "11\tView Centers by Urgency\n";
    cout << "12\tView Requests by Urgency\n";
    cout << "----------------------------------------------\n";
    cout << "13\tHandle Request\n";
    cout << "==============================================\n";
    cout << endl;
}

void DisplayAlert() {
    Family* urgentFamily = mostUrgentFamily();
    Center* urgentCenter = mostUrgentCenter();
    int alertCount = 0;

    cout << "==============================================\n";
    cout << "                    ALERTS                    \n";
    cout << "==============================================\n";
    cout << fixed << setprecision(2);

    if(urgentFamily != nullptr)
    {
        cout << "ALERT: Family " << urgentFamily->ID << " is lowest on supplies (most urgent)\n";
        cout << "\tWeighted Supplies per Member: " << familySuppliesPerMember(urgentFamily) << endl;
        alertCount++;
    }

    if(urgentCenter != nullptr)
    {
        cout << "ALERT: Center " << urgentCenter->ID << " is lowest on supplies (most urgent)\n";
        cout << "\tWeighted Supplies per Member: " << centerSuppliesPerMember(urgentCenter) << endl;
        alertCount++;
    }

    if(alertCount == 0)
        cout << "No alerts right now!\n";

    cout << "==============================================\n";
}