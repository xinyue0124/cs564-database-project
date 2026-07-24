#include "catalog.h"
#include "query.h"


// forward declaration
const Status ScanSelect(const string & result, 
			const int projCnt, 
			const AttrDesc projNames[],
			const AttrDesc *attrDesc, 
			const Operator op, 
			const char *filter,
			const int reclen);

/*
 * Selects records from the specified relation.
 *
 * Returns:
 * 	OK on success
 * 	an error code otherwise
 */

const Status QU_Select(const string & result, 
		       const int projCnt, 
		       const attrInfo projNames[],
		       const attrInfo *attr, 
		       const Operator op, 
		       const char *attrValue)
{
   // Qu_Select sets up things and then calls ScanSelect to do the actual work
    cout << "Doing QU_Select " << endl;

    // Validate project count
    if (projCnt <= 0) {
        cout << "Invalid project count" << endl;
        return BADSCANPARM; // Assuming BADSCANPARM is a defined error code
    }

    // Array to store attribute descriptions
    AttrDesc attrDescArray[projCnt];

    // Populate attribute descriptions
    for (int i = 0; i < projCnt; i++) {
        Status status = attrCat->getInfo(projNames[i].relName, projNames[i].attrName, attrDescArray[i]);
        if (status != OK) return status;
    }

    // Calculate the total length of a record
    int recordLength = 0;
    for (int i = 0; i < projCnt; i++) {
        recordLength += attrDescArray[i].attrLen;
    }

    AttrDesc attrDesc;
    if (attr == NULL) {
        // Use first attribute if no specific attribute is provided
        Status status = attrCat->getInfo(projNames[0].relName, projNames[0].attrName, attrDesc);
        if (status != OK) return status;
        return ScanSelect(result, projCnt, attrDescArray, &attrDesc, op, NULL, recordLength);
    }

    // Retrieve the description of the specified attribute
    Status status = attrCat->getInfo(attr->relName, attr->attrName, attrDesc);
    if (status != OK) return status;

    // Perform the selection scan
    return ScanSelect(result, projCnt, attrDescArray, &attrDesc, op, attrValue, recordLength);
}



const Status ScanSelect(const string & result, 
#include "stdio.h"
#include "stdlib.h"
			const int projCnt, 
			const AttrDesc projNames[],
			const AttrDesc *attrDesc, 
			const Operator op, 
			const char *filter,
			const int reclen)
{
    cout << "Doing HeapFileScan Selection using ScanSelect()" << endl;

    // Initialize file scans
    Status status;
    InsertFileScan resultRel(result, status);
    HeapFileScan scan(attrDesc->relName, status);

    char outputData[reclen];
    Record outputRec = {outputData, reclen};

    // Convert filter value to appropriate type if not NULL
    if (filter != NULL) {
        if (attrDesc->attrType == INTEGER) {
            *((int*)filter) = atoi(filter);
        } else if (attrDesc->attrType == FLOAT) {
            *((float*)filter) = atof(filter);
        }
    }

    // Declare RID before its usage
    RID rid;

    // Start the scan
    if (filter == NULL) {
        status = scan.startScan(0, 0, static_cast<Datatype>(attrDesc->attrType), filter, op);
    } else {
        status = scan.startScan(attrDesc->attrOffset, attrDesc->attrLen, static_cast<Datatype>(attrDesc->attrType), filter, op);
    }
    if (status != OK) return status;

    // Iterate over records
    while (scan.scanNext(rid) == OK) {
        Record rec;
        status = scan.getRecord(rec);
        assert(status == OK);

        // Project the required attributes
        int outputOffset = 0;
        for (int i = 0; i < projCnt; i++) {
            memcpy(outputData + outputOffset, (char*)rec.data + projNames[i].attrOffset, projNames[i].attrLen);
            outputOffset += projNames[i].attrLen;
        }

        // Insert the projected record into the result relation
        RID outRID;
        status = resultRel.insertRecord(outputRec, outRID);
        assert(status == OK);
    }

    return OK;
}



