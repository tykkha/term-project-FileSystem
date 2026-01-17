/**************************************************************
* Class::  CSC-415-01 Spring 2025
* Name:: Joe Adam, Alison John, Sergio Aguilar
* Student IDs:: 923740048, 921183754, 921140724
* GitHub-Name:: Jadam000
* Group-Name:: Sequoia
* Project:: Basic File System
*
* File:: VCB.c
*
* Description::
* Sets up the Volume Control Block (VCB).
* Manages free space using a bitmap.
* Allocates free blocks when needed.
**************************************************************/

#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>   
#include <stdio.h>
#include <string.h>
#include "fsLow.h"
#include "VCB.h"

// bitmap to track free and used blocks
uint8_t *freeSpaceMap = NULL;

// total number of bits = number of blocks in the system
uint64_t totalBits = 0;

// size of bitmap in bytes
uint64_t totalBytes = 0;

// how many blocks we need to store the bitmap
uint64_t requiredBlocks = 0;

/**
 * initFreeSpace:
 * sets up the free space bitmap when formatting volume
 * 
 * how it works:
 * - figures out how many bits and bytes are needed
 * - allocates memory
 * - marks VCB area as already "used"
 * 
 * returns:
 * - block number where the bitmap starts
 * - -1 if error
 */
uint64_t initFreeSpace(uint64_t numberOfBlocks, uint64_t blockSize) {
    totalBits = numberOfBlocks;
    totalBytes = (totalBits + 7) / 8; // round up to full bytes
    requiredBlocks = (totalBytes + (blockSize - 1)) / blockSize; // round up to full blocks

    // allocate memory for the free space map
    freeSpaceMap = (uint8_t *)malloc(requiredBlocks * blockSize);
    if (freeSpaceMap == NULL) {
        printf("Error: failed to allocate memory for free space bitmap.\n");
        return -1;
    }

    // set everything to 0 (meaning all blocks are free)
    memset(freeSpaceMap, 0, requiredBlocks * blockSize);

    // mark blocks 0,1,2... for VCB, bitmap, etc. as already used
    for (int i = 0; i < (requiredBlocks + 1); i++) {
        freeSpaceMap[i / 8] |= (1 << (i % 8));
    }

    // write the free space bitmap to disk
    LBAwrite(freeSpaceMap, requiredBlocks, 1);

    return 1;
}

/**
 * AllocateBlocks:
 * finds a number of consecutive free blocks and marks them as used
 * 
 * how it works:
 * - walks through the bitmap one bit at a time
 * - looks for N free blocks in a row
 * - updates bitmap and saves it to disk
 * 
 * returns:
 * - starting block number of allocation
 * - -1 if not enough space
 */
int AllocateBlocks(uint64_t NumberOfBlocks) {
    uint64_t consecutiveBlocks = 0;
    uint64_t startIndex = 0;

    for (uint64_t i = 0; i < totalBits; i++) {
        uint64_t byteIndex = i / 8;
        uint8_t bitIndex = i % 8;

        // if block is free (bit is 0)
        if (!(freeSpaceMap[byteIndex] & (1 << bitIndex))) {
            if (consecutiveBlocks == 0) {
                startIndex = i; // remember first free block
            }
            consecutiveBlocks++;

            // found enough free blocks
            if (consecutiveBlocks == NumberOfBlocks) {
                for (uint64_t j = 0; j < NumberOfBlocks; j++) {
                    uint64_t bitToSet = startIndex + j;
                    freeSpaceMap[bitToSet / 8] |= (1 << (bitToSet % 8));
                }

                // save updated bitmap to disk
                LBAwrite(freeSpaceMap, requiredBlocks, 1);
                return startIndex; // return first block of allocation
            }
        } else {
            // reset if we hit a block already used
            consecutiveBlocks = 0;
        }
    }

    printf("Not enough consecutive free blocks available.\n");
    return -1;
}
