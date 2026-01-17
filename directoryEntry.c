/**************************************************************
* Class::  CSC-415-01 Spring 2024
* Name:: Alison John, Joe Adam, Sergio Aguilar 
* Student IDs:: 921183754, 923740048, 921140724
* GitHub-Name:: Sequoia
* Group-Name:: Jadam000
* Project:: Basic File System
*
* File:: mfs.h
* 
* Description:: Description of directory entry sturct.

*
**************************************************************/

#include "directoryEntry.h"
#include "VCB.h"
#include <stdio.h>
#include <string.h>

#define B_CHUNK_SIZE 512

// This function initialises the root directory.
// Memory required for stroing DE is calculated here,
// the root directories are set "." and ".." 
// They are passed onto LBAwrite
uint64_t createDirectory(uint64_t numberOfEntries, struct directoryEntry *parent, 
uint64_t blockSize) {
    uint64_t bytesNeeded = numberOfEntries * sizeof(struct directoryEntry);
    uint64_t blockNeeded = (bytesNeeded + (blockSize - 1)) / blockSize;
    uint64_t actualBytesNeeded = blockNeeded * B_CHUNK_SIZE;

    uint64_t actualEntries = actualBytesNeeded / sizeof(struct directoryEntry);
    struct directoryEntry *new = malloc(actualBytesNeeded);
    uint64_t position = AllocateBlocks(blockNeeded);
    if (position == -1) {
        printf("Failed to allocate blocks for the directory.\n");
        free(new);
        return -1;
    }

    if (new == NULL){
        printf("Error in allocating memory for create DE, check the DE");
    }

    // Initialize entries as free or used
    for (uint64_t i = 2; i < actualEntries; i++) {
        new[i].issued = false;
        new[i].name[0] = '\0';
    }

    // Set root and parent directories
    strcpy(new[0].name, ".");
    new[0].loc = position;
    new[0].size = actualEntries * sizeof(struct directoryEntry);
    new[0].isDir = true;
    new[0].issued = true;
    time_t current = time(NULL);
    new[0].created = current;
    new[0].accessed = current;


    // Set parent directory entry
    strcpy(new[1].name, "..");
    new[1].loc = position;
    new[1].size = new[0].size;
    new[1].isDir = true;
    new[1].issued = true;
    new[1].created = current;
    new[1].accessed = current;
    
    // Copy the newly created directory entries to the root pointer
    memcpy(parent, new, actualBytesNeeded);

    LBAwrite(new, blockNeeded, position);

    return position;
}
