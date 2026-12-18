#include <iostream>
#include <string>
#include <fstream>
#include <ctime>
using namespace std;

const int MAX_TRANSACTIONS = 100;
const int MAX_FAMILIES = 100;
const int MAX_CENTERS = 100;

const int MAX_REQUESTS = 100;

const int MAX_FAMILIES_PER_CENTER = 10;
const int MAX_TRANSACTIONS_PER_CENTER = 10;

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

int reliefRequestCount = 0;
TransactionRequest reliefRequests[MAX_REQUESTS];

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


    fileToRead.open("data/reliefRequests");
    fileToRead >> reliefRequestCount;
    for(int i = 0; i < reliefRequestCount; i++)
    {
        fileToRead >> reliefRequests[i].ID;

        int enumVal;
        fileToRead >> enumVal;
        reliefRequests[i].status = (RequestStatus)enumVal;

        fileToRead >> reliefRequests[i].requestedAt; 
        fileToRead >> reliefRequests[i].neededBy; 

        if(reliefRequests[i].requestedBy == FamilyTarget)
            fileToRead >> reliefRequests[i].target.family->ID;
        else fileToRead >> reliefRequests[i].target.center->ID;

        fileToRead >> reliefRequests[i].requestedAmount.food >>
                      reliefRequests[i].requestedAmount.water >>
                      reliefRequests[i].requestedAmount.medicine;


        fileToRead >> reliefRequests[i].resolvedAt;

        string IDRead;
        fileToRead >> IDRead;
        if(IDRead != "nullptr")
            reliefRequests[i].resolvedTransaction = referenceTransactionByID(IDRead);
        else reliefRequests[i].resolvedTransaction = nullptr;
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


    fileToSave.open("data/reliefRequests");
    fileToSave << reliefRequestCount << endl;
    for(int i = 0; i < reliefRequestCount; i++)
    {
        fileToSave << reliefRequests[i].ID << endl;
        fileToSave << static_cast<int>(reliefRequests[i].status) << endl;
        fileToSave << reliefRequests[i].requestedAt << endl; 
        fileToSave << reliefRequests[i].neededBy << endl; 

        if(reliefRequests[i].requestedBy == FamilyTarget)
            fileToSave << reliefRequests[i].target.family->ID << endl;
        else fileToSave << reliefRequests[i].target.center->ID << endl;

        fileToSave << reliefRequests[i].requestedAmount.food << " " << 
                      reliefRequests[i].requestedAmount.water << " " << 
                      reliefRequests[i].requestedAmount.medicine << endl;


        fileToSave << reliefRequests[i].resolvedAt << endl; 
        if(reliefRequests[i].resolvedTransaction != nullptr)
            fileToSave << reliefRequests[i].resolvedTransaction->ID << endl;
        else fileToSave << "nullptr" << endl;
    }
    fileToSave.close();
}