/**************************************************************
* Class::  CSC-415-01 Spring 2025
* Name:: Joe Adam, Alison John, Sergio Aguilar
* Student IDs:: 923740048, 921183754, 921140724
* GitHub-Name:: Jadam000
* Group-Name:: Sequoia
* Project:: Basic File System
*
* File:: VCB.h
*
* Description:: 
* Defines the Volume Control Block (VCB) structure.
* Handles volume size, block size, root directory, and free space info.
* Provides functions to initialize free space and allocate blocks.
**************************************************************/
#ifndef VCB_H
#define VCB_H

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include <stdlib.h> 
#include <string.h>

#include "fsLow.h"

// structure for the Volume Control Block (VCB)
// keeps track of volume metadata like size, block size, root directory, and free space
struct VolumeControlBlock {
	uint64_t signature;          // unique ID for the file system
	uint64_t volumeSize;         // total volume size in bytes
	uint64_t blockSize;          // size of each block in bytes
	uint64_t rootDirBlock;       // block number where root directory starts
	uint64_t freeSpaceBitmap;    // block number where free space bitmap is stored
	char volumeName[32];         // optional name of the volume
};

// function to set up the free space bitmap on disk
uint64_t initFreeSpace(uint64_t numberOfBlocks, uint64_t blockSize); 

// function to allocate blocks from free space
// returns the starting block index of allocated space
int AllocateBlocks(uint64_t NumberOfBlocks);

#endif
