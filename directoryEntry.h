/**************************************************************
* Class::  CSC-415-01 Spring 2025
* Name:: Joe Adam, Alison John, Sergio Aguilar
* Student IDs:: 923740048, 921183754, 921140724
* GitHub-Name:: Jadam000
* Group-Name:: Sequoia
* Project:: Basic File System
*
* File:: directoryEntry.h
*
* Description:: 
*  Defines what a directory entry looks like.
*  Provides the function to create a new directory on disk.
**************************************************************/
#ifndef DIRECTORY_ENTRY_H
#define DIRECTORY_ENTRY_H
#define D_ENTRIES 51


#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include <stdlib.h> 
#include <string.h>


#include "fsLow.h"
#include "VCB.h"

//how file or entry is stored
typedef struct directoryEntry{
    uint64_t loc;        // where it's saved on disk (block number)
    uint64_t size;       // size in bytes
    time_t created;      // when it was made
    time_t accessed;     // when it was last opened
    char name[256];      // name of the file or folder
    bool isDir;          // true if it's a directory
    bool issued;         // true if entry is active (used)
} directoryEntry;

uint64_t createDirectory(uint64_t numberOfEntries, struct directoryEntry *parent, 
uint64_t blockSize);

#endif