#include "catalog.h"
#include "query.h"


/*
 * Deletes records from a specified relation.
 *
 * Returns:
 * 	OK on success
 * 	an error code otherwise
 */

const Status QU_Delete(const string & relation, 
		       const string & attrName, 
		       const Operator op,
		       const Datatype type, 
		       const char *attrValue)
{
// part 6
    cout << "Doing QU_Delete" << endl;
    Status status;
    HeapFileScan* scanner = new HeapFileScan(relation, status);
    if (status != OK) {
        delete scanner;
        return status;
    }

    AttrDesc attrDesc;
    attrCat->getInfo(relation, attrName, attrDesc);
    if (status != OK) {
        delete scanner;
        return status;
    }

    // Set up filter value
    int valInt;
    float valFloat;
    const char* filterValue = nullptr;
    switch (type) {
        case 0: // String
            filterValue = attrValue;
            break;
        case 1: // Integer
            valInt = atoi(attrValue);
            filterValue = reinterpret_cast<char*>(&valInt);
            break;
        case 2: // Float
            valFloat = atof(attrValue);
            filterValue = reinterpret_cast<char*>(&valFloat);
            break;
    }

    status = scanner->startScan(attrDesc.attrOffset, attrDesc.attrLen, type, filterValue, op);
    if (status != OK) {
        delete scanner;
        return status;
    }

    RID rid;
    bool deletionErrorOccurred = false;
    while ((status = scanner->scanNext(rid)) == OK) {
        if ((status = scanner->deleteRecord()) != OK) {
            deletionErrorOccurred = true;
            break;
        }
    }

    scanner->endScan();
    delete scanner;

    if (deletionErrorOccurred) {
        return status;
    }
    
    return OK;
}

