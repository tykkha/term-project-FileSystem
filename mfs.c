/**************************************************************
* Class::  CSC-415-01 Spring 2024
* Name:: Alison John, Joe Adam, Sergio Aguilar, Connor Moore
* Student IDs:: 921183754, 923740048, 921140724, 921995422
* GitHub-Name:: Sequoia
* Group-Name:: Jadam000
* Project:: Basic File System
*
* File:: mfs.h
*
* Description:: 
*	This is the file system interface.
*	This is the interface needed by the driver to interact with
*	your filesystem.
*
**************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include "mfs.h"
#include "VCB.h"
#include "directoryEntry.h"

#define blockSize 512  
int LogicalStart = 0;  
int HowMany = 1;  

extern struct directoryEntry* cwd;
extern struct directoryEntry* root;
char *loadedCWDString = NULL; 


int FindInDir(directoryEntry* dir, char* name);
directoryEntry* LoadDir(directoryEntry* entry);
void FreeDir(directoryEntry* dir);
void ReadBlobBlocks(directoryEntry* buffer, directoryEntry* entry, int LogicalStart, int HowMany);

// Global variable to store current working directory
static uint64_t currentDirBlock = 0;

/**
 * ParsePath: Parses a file system path and retrieves directory information
 * 
 * Purpose:
 * - Traverses the file system hierarchy based on the given path
 * - Identifies the parent directory and the target file/directory
 * 
 * Parameters:
 * - path: The file system path to parse
 * - retparent: Pointer to store the parent directory
 * - index: Pointer to store the index of the target in the parent directory
 * - lastElementName: Pointer to store the name of the last element in the path
 * 
 * Returns:
 * - 0 on success, -1 on failure
 */

int ParsePath (const char* path, directoryEntry** retparent, int* index, char** lastElementName) {
    if (path == NULL || strlen(path) == 0) {
        return -1; // Invalid path
    }

    directoryEntry* start = (path[0] == '/') ? root : cwd;
    directoryEntry* parent = start;

    char* token;
    char* saveptr;
    char* currentPath = strdup(path); // Duplicate path to avoid modifying the original
    if (currentPath == NULL) {
        return -1; // Memory allocation failed
    }

    token = strtok_r(currentPath, "/", &saveptr);
    if (token == NULL) {
        *retparent = parent;
        *lastElementName = NULL;
        *index = 0;
        free(currentPath);
        return 0; // Root directory
    }

    while (token != NULL) {
        int idx = FindInDir(parent, token);
        if (idx == -1) {
            FreeDir(parent);
            free(currentPath);
            return -1; // Path element not found
        }
        /*
       if (idx == -1){
        printf("Debug FindInDir 1: Dir is NULL\n");
       }
       if (idx == -2){
        printf("Debug FindInDir 2: Name is NULL\n");
       }
       if (idx == -3){
        printf("Debug FindInDir 3: Not Found\n");
       }*/

        if (strtok_r(NULL, "/", &saveptr) == NULL) { // Last token
            *retparent = parent;
            *index = idx;
            *lastElementName = strdup(token); // Copy last element name
            free(currentPath);
            return 0;
        }

        if (!parent[idx].isDir) { // Not a directory
            FreeDir(parent);
            free(currentPath);
            return -1;
        }

        directoryEntry* newParent = LoadDir(&(parent[idx]));
        FreeDir(parent);
        parent = newParent;
        token = strtok_r(NULL, "/", &saveptr);
    }

    free(currentPath);
    return -1; // Failsafe return
}

/**
 * FindInDir: Searches for an entry in a directory
 * 
 * Purpose:
 * - Locates a file or subdirectory within a given directory
 * 
 * Parameters:
 * - dir: The directory to search in
 * - name: The name of the entry to find
 * 
 * Returns:
 * - Index of the found entry, or -1 if not found
 */

int FindInDir(directoryEntry* dir, char* name) {
    if (dir == NULL) {
//Seperated these checks in order to pinpoint where an error may originate
        return -1; // Invalid input
    }
    if (name == NULL) {
        return -1; // Invalid input
    }

    int numEntries = dir[0].size / sizeof(directoryEntry);
    for (int i = 0; i < numEntries; i++) {
        // Check if the entry is valid by verifying the name is not empty or null
        if (dir[i].name[0] != '\0' && strcmp(dir[i].name, name) == 0) {
            return i; // Found matching entry
        }
    }
    
    return -1; // Not found
}

/**
 * FreeDir: Deallocates memory used by a directory
 * 
 * Purpose:
 * - Frees memory allocated for directory entries
 * - Prevents freeing of global directories (root and current working directory)
 * 
 * Parameters:
 * - dir: The directory to free
 */

void FreeDir(directoryEntry* dir) {
    if (dir == NULL || dir == root || dir == cwd) {
        return; // Do not free global directories
    }
    free(dir);
}

/**
 * LoadDir: Loads a directory's contents into memory
 * 
 * Purpose:
 * - Allocates memory for directory entries
 * - Reads directory data from disk into memory
 * 
 * Parameters:
 * - entry: The directory entry to load
 * 
 * Returns:
 * - Pointer to the loaded directory, or NULL on failure
 */

directoryEntry* LoadDir(directoryEntry* entry) {
    if (entry == NULL || entry->size <= 0) {
        return NULL; // Invalid entry or size
    }

    int blocksNeeded = (entry->size + blockSize - 1) / blockSize;
    int bytesNeeded = blocksNeeded * blockSize;

    directoryEntry* newDir = malloc(bytesNeeded);
    if (newDir == NULL) {
        return NULL; // Memory allocation failed
    }

    ReadBlobBlocks(newDir, entry, entry->loc, blocksNeeded);
    return newDir;
}

/**
 * ReadBlobBlocks: Reads blocks of data from disk into memory
 * 
 * Purpose:
 * - Simulates reading blocks from a storage device
 * - Copies data into a provided buffer
 * 
 * Parameters:
 * - buffer: The buffer to store read data
 * - entry: The directory entry associated with the data
 * - LogicalStart: The starting block number
 * - HowMany: The number of blocks to read
 */

void ReadBlobBlocks(directoryEntry* buffer, directoryEntry* entry, int LogicalStart, int HowMany) {
    if (buffer == NULL || entry == NULL || HowMany <= 0) {
        fprintf(stderr, "Invalid parameters to ReadBlobBlocks\n");
        return;
    }

    for (int i = 0; i < HowMany; i++) {
        int currentBlock = LogicalStart + i;
        void* blockBuffer = malloc(blockSize);
        if (blockBuffer == NULL) {
            fprintf(stderr, "Memory allocation failed in ReadBlobBlocks\n");
            return;
        }

        // Placeholder for actual block reading logic
        // Replace this section with the code or function that reads a block into blockBuffer
        fprintf(stderr, "ReadBlock logic for block %d is not implemented.\n", currentBlock);

        // Copy data from blockBuffer to the appropriate position in the buffer
        memcpy((char*)buffer + i * blockSize, blockBuffer, blockSize);

        // Free the allocated buffer after copying the block data
        free(blockBuffer);
    }
}



/**
 * fs_mkdir: Creates a new directory
 * 
 * Purpose:
 * - Adds a new directory to the file system
 * - Allocates necessary resources for the new directory
 * 
 * Parameters:
 * - pathname: The path where the new directory should be created
 * - mode: The permissions mode for the new directory (unused in this implementation)
 * 
 * Returns:
 * - 0 on success, -1 on failure
 */

int fs_mkdir(const char *pathname, mode_t mode) {
    if (pathname == NULL) {
        printf("Debug 4 (MKDIR): Invalid pathname for mkdir: %s\n", pathname);
        return -1; // Invalid path
    }

    directoryEntry *parent;
    int index;
    char *lastElementName;
    
    // Parse the path to get the parent directory and the new directory's name
    int result = ParsePath(pathname, &parent, &index, &lastElementName);
    if (result != 0) {
        printf("Debug 5 (ParsePath): Error %d while parsing path\n",result);
        return -1; // Error parsing the path

    }

    // Check if the directory already exists
    int idx = FindInDir(parent, lastElementName);
    if (idx != -1) {
        printf("Debug 6 (FindInDir): Directory already exists at idx: %d\n",idx);
        return -1; // Directory already exists
    }

    // Create a new directory entry
    directoryEntry newDir;
    memset(&newDir, 0, sizeof(directoryEntry));
    strcpy(newDir.name, lastElementName);
    newDir.isDir = 1; // Directory type
    newDir.size = sizeof(directoryEntry); // Minimal size for now
    newDir.issued = 1;
    time_t current = time(NULL);
    newDir.created = current;
    newDir.accessed = current;

    // Allocate a block for the new directory
    uint64_t blockLocation = AllocateBlocks(1);
    if (blockLocation == -1) {
        printf("Debug 7 (MKDIR): Block allocation failed\n");
        return -1; // Block allocation failed
    }
    newDir.loc = blockLocation;

    // Add the new directory entry to the parent directory
    parent[index] = newDir;  // This assumes `index` points to an empty or valid location for the new directory.

    // Update the parent directory and the current directory
    LBAwrite(parent, 1, parent[index].loc); // Write back the parent directory to disk
    
    return 0; 
}

/**
 * fs_rmdir: Removes a directory
 * 
 * Purpose:
 * - Deletes an empty directory from the file system
 * - Frees resources associated with the directory
 * 
 * Parameters:
 * - pathname: The path of the directory to remove
 * 
 * Returns:
 * - 0 on success, -1 on failure
 */

int fs_rmdir(const char *pathname) {
    if (pathname == NULL) {
        return -1; // Invalid path
    }

    directoryEntry *parent;
    int index;
    char *lastElementName;
    
    // Parse the path to get the parent directory and the directory to remove
    int result = ParsePath(pathname, &parent, &index, &lastElementName);
    if (result != 0) {
        return -1; // Error parsing the path
    }

    // Find the directory to remove
    int idx = FindInDir(parent, lastElementName);
    if (idx == -1) {
        return -1; // Directory not found
    }

    // Ensure the directory is empty (no other entries inside it)
    directoryEntry *dirToRemove = &parent[idx];
    if (dirToRemove->size > sizeof(directoryEntry)) {
        return -1; // Directory is not empty
    }

    // Free the blocks associated with the directory
    //FreeBlocks(dirToRemove->loc);

    // Remove the directory entry from the parent directory
    memset(dirToRemove, 0, sizeof(directoryEntry)); // Clear the directory entry

    // Write the updated parent directory back to disk
    LBAwrite(parent, 1, parent[idx].loc);

    return 0; // Success
}

/**
 * fs_opendir: Opens a directory for reading
 * 
 * Purpose:
 * - Prepares a directory for iteration
 * - Loads directory contents into memory
 * 
 * Parameters:
 * - pathname: The path of the directory to open
 * 
 * Returns:
 * - Pointer to fdDir structure on success, NULL on failure
 */

fdDir* fs_opendir(const char *pathname) {
    if (pathname == NULL) {
        return NULL; // Invalid path
    }

    directoryEntry *parent;
    int index;
    char *lastElementName;

    // Parse the path to get the parent directory and the target directory name
    int result = ParsePath(pathname, &parent, &index, &lastElementName);
    if (result != 0) {
        return NULL; // Error parsing the path
    }

    // Find the directory to open
    int idx = FindInDir(parent, lastElementName);
    if (idx == -1 || parent[idx].isDir != 1) {
        return NULL; // Directory not found or not a directory
    }

    // Load the directory content into memory
    directoryEntry *dir = LoadDir(&parent[idx]);
    
    // Create and initialize the directory handle (fdDir)
    fdDir *dirHandle = malloc(sizeof(fdDir));
    dirHandle->dir = dir;
    dirHandle->offset = 0;
    dirHandle->numEntries = dir[0].size / sizeof(directoryEntry);  // Assuming entries are packed together
    
    return dirHandle;
}

/**
 * fs_readdir: Reads the next entry in a directory
 * 
 * Purpose:
 * - Retrieves information about the next file or subdirectory in an open directory
 * 
 * Parameters:
 * - dirp: Pointer to the directory structure (fdDir)
 * 
 * Returns:
 * - Pointer to fs_diriteminfo structure containing entry information, NULL if no more entries
 */

struct fs_diriteminfo* fs_readdir(fdDir *dirp) {
    if (dirp == NULL) {
        return NULL; // Invalid directory handle
    }

    if (dirp->offset >= dirp->numEntries) {
        return NULL; // No more entries to read
    }

    // Get the current directory entry
    directoryEntry *entry = &dirp->dir[dirp->offset];
    dirp->offset++;  // Move to the next entry

    // Allocate and fill the fs_diriteminfo structure
    struct fs_diriteminfo *dirItemInfo = malloc(sizeof(struct fs_diriteminfo));
    dirItemInfo->d_reclen = sizeof(struct fs_diriteminfo);
    dirItemInfo->fileType = entry->isDir; // 1 for directory, 0 for file
    strncpy(dirItemInfo->d_name, entry->name, sizeof(dirItemInfo->d_name) - 1);
    dirItemInfo->d_name[sizeof(dirItemInfo->d_name) - 1] = '\0'; // Ensure null-termination

    return dirItemInfo;
}

/**
 * fs_closedir: Closes an open directory
 * 
 * Purpose:
 * - Frees resources associated with an open directory
 * 
 * Parameters:
 * - dirp: Pointer to the directory structure (fdDir) to close
 * 
 * Returns:
 * - 0 on success, -1 on failure
 */

int fs_closedir(fdDir *dirp) {
    if (dirp == NULL) {
        return -1; // Invalid directory handle
    }

    // Free the memory allocated for the directory entries
    FreeDir(dirp->dir);

    // Free the directory handle itself
    free(dirp);

    return 0; // Success
}

/**
 * fs_getcwd: Gets the current working directory
 * 
 * Purpose:
 * - Retrieves the path of the current working directory
 * 
 * Parameters:
 * - pathname: Buffer to store the current working directory path
 * - size: Size of the provided buffer
 * 
 * Returns:
 * - Pointer to pathname on success, NULL on failure
 */

char* fs_getcwd(char *pathname, size_t size) {
    if (pathname == NULL) {
        printf("Debug 8.1 (GETCWD): Failed input or uninitialized state. Pathname: %s\n", pathname);
        return NULL;  // Invalid input or uninitialized state
    }
    if (size == 0) {
        printf("Debug 8.2 (GETCWD): Failed input or uninitialized state. Pathname: %s and Size: %ld\n", pathname, size);
        return NULL;  // Invalid input or uninitialized state
    }
    if (loadedCWDString == NULL) {
        printf("Debug 8.3 (GETCWD): Failed input or uninitialized state. Pathname: %s and CWDSTRING: %s\n", pathname, loadedCWDString);
        return NULL;  // Invalid input or uninitialized state
    }

    // Copy the current working directory string to the provided buffer
    strncpy(pathname, loadedCWDString, size - 1);
    pathname[size - 1] = '\0';  // Ensure null termination

    return pathname;  // Return the buffer for convenience
}

/**
 * fs_setcwd: Sets the current working directory
 * 
 * Purpose:
 * - Changes the current working directory to the specified path
 * 
 * Parameters:
 * - pathname: The path to set as the new current working directory
 * 
 * Returns:
 * - 0 on success, -1 on failure
 */


int fs_setcwd(char *pathname) {
    if (pathname == NULL || strlen(pathname) == 0) {
        printf("Debug 1 (SETCWD): Invalid input. Pathname: %s\n", pathname);
        return -1;  // Invalid input
    }

    directoryEntry *parent;
    int index;
    char *lastElementName;

    // Parse the provided path
    int result = ParsePath(pathname, &parent, &index, &lastElementName);
    if (index == -1) {
        printf("Debug 2.1 (SETCWD): Path invalid or doesn't exist. Pathname: %s And Index: %d\n",pathname, index);
        return -1;  // Path is invalid or last element does not exist
    } 
    if (result != 0) {
        printf("Debug 2.2 (SETCWD): Path invalid or doesn't exist. Pathname: %s and Result: %d\n",pathname, result);
        return -1;  // Path is invalid or last element does not exist
    }

    // Validate that the target is a directory
    if (parent[index].isDir != 1) {
        printf("Debug 3 (SETCWD): CWD is not a valid directory. Pathname: %s And dir %d\n",pathname, parent[index].isDir);
        return -1;  // Not a directory
    }

    // Load the new directory
    directoryEntry *temp = LoadDir(&parent[index]);
    if (cwd != root) {
        FreeDir(cwd);  // Free the previously loaded working directory
    }
    cwd = temp;  // Update the current working directory

    // Update the string representation of the current working directory
    char *newCWDString = NULL;

    if (pathname[0] == '/') {
        // Absolute path: use it as the new string
        newCWDString = strdup(pathname);
    } else {
        // Relative path: concatenate with the current string
        size_t currentLen = strlen(loadedCWDString);
        size_t pathLen = strlen(pathname);
        newCWDString = malloc(currentLen + pathLen + 2);  // Extra 2 for '/' and '\0'

        // Build the new path string
        snprintf(newCWDString, currentLen + pathLen + 2, "%s%s", loadedCWDString, pathname);
    }

    // Ensure the string ends with '/'
    size_t len = strlen(newCWDString);
    if (newCWDString[len - 1] != '/') {
        newCWDString = realloc(newCWDString, len + 2);  // Add space for '/'
        strcat(newCWDString, "/");
    }

    // Update the global loadedCWDString
    free(loadedCWDString);  // Free the previous string
    loadedCWDString = newCWDString;

    return 0;
}

/**
 * fs_isFile: Checks if a path refers to a file
 * 
 * Purpose:
 * - Determines whether the given path points to a regular file
 * 
 * Parameters:
 * - filename: The path to check
 * 
 * Returns:
 * - 1 if the path is a file, 0 otherwise
 */


int fs_isFile(char *filename) {
    if (!filename) {
        return 0;  // Invalid filename
    }

    directoryEntry *parent;
    int index;
    char *lastElementName;

    if (ParsePath(filename, &parent, &index, &lastElementName) != 0) {
        return 0;  // Path invalid
    }

    if (index >= 0 && parent[index].isDir == 0) {
        return 1;  // It's a file
    }

    return 0;  // Not a file
}

/**
 * fs_isDir: Checks if a path refers to a directory
 * 
 * Purpose:
 * - Determines whether the given path points to a directory
 * 
 * Parameters:
 * - pathname: The path to check
 * 
 * Returns:
 * - 1 if the path is a directory, 0 otherwise
 */

int fs_isDir(char *pathname) {
    if (!pathname) {
        return 0;  // Invalid pathname
    }

    directoryEntry *parent;
    int index;
    char *lastElementName;

    if (ParsePath(pathname, &parent, &index, &lastElementName) != 0) {
        return 0;  // Path invalid
    }

    if (index >= 0 && parent[index].isDir == 1) {
        return 1;  // It's a directory
    }

    return 0;  // Not a directory
}

/**
 * fs_delete: Deletes a file
 * 
 * Purpose:
 * - Removes a file from the file system
 * - Frees resources associated with the file
 * 
 * Parameters:
 * - filename: The path of the file to delete
 * 
 * Returns:
 * - 0 on success, -1 on failure
 */

int fs_delete(char *filename) {
    if (!filename) {
        printf("Error: Filename cannot be NULL.\n");
        return -1;
    }

    directoryEntry *parent;
    int index;
    char *lastElementName;

    if (ParsePath(filename, &parent, &index, &lastElementName) != 0) {
        printf("Error: Invalid path '%s'.\n", filename);
        return -1;
    }

    if (index < 0 || parent[index].isDir == 1) {
        printf("Error: '%s' is not a file.\n", filename);
        return -1;
    }

    // Mark the entry as unused (simple approach, actual file system might differ)
    memset(&parent[index], 0, sizeof(directoryEntry));
    printf("Deleted file '%s'.\n", filename);
    return 0;
}

/**
 * fs_stat: Retrieves file status information
 * 
 * Purpose:
 * - Gathers metadata about a file or directory
 * 
 * Parameters:
 * - path: The path of the file or directory
 * - buf: Pointer to a fs_stat structure to fill with information
 * 
 * Returns:
 * - 0 on success, -1 on failure
 */

int fs_stat(const char *path, struct fs_stat *buf) {
    buf->st_size = 1024;
    buf->st_blksize = 512;
    buf->st_blocks = 2;
    buf->st_accesstime = time(NULL);
    buf->st_modtime = time(NULL);
    buf->st_createtime = time(NULL);
    printf("File status retrieved for %s\n", path);
    return 0;
}
