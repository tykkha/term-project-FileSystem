/**************************************************************
* Class::  CSC-415-01 Spring 2025
* Name:: Joe Adam, Alison John, Sergio Aguilar, Connor Moore
* Student IDs:: 923740048, 921183754, 921140724, 921995422
* GitHub-Name:: Jadam000
* Group-Name:: Sequoia
* Project:: Basic File System
*
* File:: fsInit.c
*
* Description:: 
*  - This file sets up or loads the file system.
*  - It checks if the volume is already formatted.
*  - If not, it formats it (creates VCB, free space map, root dir).
**************************************************************/
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <stdio.h>
#include <string.h>

#include "fsLow.h"
#include "mfs.h"
#include "directoryEntry.h"
#include "VCB.h"

#define VCB_SIGNATURE 0x922399891BCDAF00
#define D_ENTRIES 51

// function headers
uint64_t createDirectory(uint64_t numberOfEntries, struct directoryEntry *parent, 
uint64_t blockSize);
uint64_t initFreeSpace(uint64_t numberOfBlocks, uint64_t blockSize);
int AllocateBlocks(uint64_t NumberOfBlocks);

//global pointers
struct VolumeControlBlock *vcb;
struct directoryEntry *root = NULL;
struct directoryEntry *cwd = NULL;


//initFileSystem:
//Main setup when we start the system.
//checks if file system is already there.
//if not, creates VCB, free space, root directory.

int initFileSystem (uint64_t numberOfBlocks, uint64_t blockSize)
	{
	printf ("Initializing File System with %ld blocks with a block size of %ld\n", 
	numberOfBlocks, blockSize);


	// bring memrory from VCB
	vcb = (struct VolumeControlBlock *)malloc(blockSize);
	if (vcb == NULL) {
		printf("Error in allocating memory for VCB, check the initFS");
		return -1;
	}

	// check volume already formatted
	LBAread(vcb, 1, 0);

	if (vcb->signature == VCB_SIGNATURE) {
		printf("Volume Control Block is already formatted.\n");

		root = malloc(D_ENTRIES * sizeof(struct directoryEntry));
		if (root == NULL){
			printf("Could not allocate memory for root.\n");
			return -1;
		}

		if (vcb->rootDirBlock != 0){
			LBAread(root, vcb->rootDirBlock, 1);
		} else {
			uint64_t freeSpaceStart = initFreeSpace(numberOfBlocks, blockSize);
			vcb->freeSpaceBitmap = freeSpaceStart;

			//create root directory after checking for existing formatted root
			uint64_t DE = createDirectory(D_ENTRIES, root, blockSize);
			if (DE == 0){
				printf("Directory not created in FS_INIT!!\n");
				return -1;
			}

			vcb->rootDirBlock = DE;
			LBAwrite(vcb, 1, 0);
		}
		//allocate memory for cwd(current working dir)
		cwd = malloc(sizeof(struct directoryEntry)); // Allocate memory for one directoryEntry
		if (cwd == NULL) {
			printf("Failed to allocate memory for cwd.\n");
			free(root);
			exit(EXIT_FAILURE);
		}
		memcpy(cwd, &root[1], sizeof(struct directoryEntry));
	} else {
		//free steup
		vcb->signature = VCB_SIGNATURE;
		vcb->volumeSize = numberOfBlocks * blockSize;
		vcb->blockSize = blockSize;
		vcb->rootDirBlock = 0;
		vcb->freeSpaceBitmap = 1;
		strcpy(vcb->volumeName, "Volume415");

		//initialize free space bitmap
		uint64_t freeSpaceStart = initFreeSpace(numberOfBlocks,blockSize);
		vcb->freeSpaceBitmap = freeSpaceStart;

		root = malloc(D_ENTRIES * sizeof(struct directoryEntry));
		if (root == NULL){
			printf("Could not allocate memory for root\n");
			return -1;
		}

		uint64_t DE = createDirectory(D_ENTRIES, root, blockSize);
		if (DE == 0){
			printf("Directory not created in FS_INIT!!\n");
			return -1;
		}

		//allocate memory for cwd
    	cwd = malloc(sizeof(struct directoryEntry)); // Allocate memory for one directoryEntry
    	if (cwd == NULL) {
        	printf("Failed to allocate memory for cwd.\n");
        	free(root);
        	exit(EXIT_FAILURE);
    	}

    	//copy the second entry from root to cwd
    	memcpy(cwd, &root[1], sizeof(struct directoryEntry));

		//update VCB with the root directory block
		vcb->rootDirBlock = DE;

		//write the initialized VCB back to block 0
		LBAwrite(vcb, 1, 0);
	}

	return 0;
	}

// exitFileSystem:
// Cleans up when shutting down.
// Frees memory.

void exitFileSystem ()
	{
	printf ("System exiting\n");
		if (vcb) {
			free(vcb);
			vcb = NULL;
		}

	}