/**************************************************************
* Class::  CSC-415-01 Spring 2025
* Name:: Joe Adam, Alison John, Sergio Aguilar
* Student IDs:: 923740048, 921183754, 921140724
* GitHub-Name:: Jadam000
* Group-Name:: Sequoia
* Project:: Basic File System
*
* File:: b_io.c
*
* Description:: Basic File System - Key File I/O Operations
*
**************************************************************/
#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "b_io.h"

// Configuration Constants
#define MAXFCBS 20          // Maximum number of concurrent open files
#define B_CHUNK_SIZE 512    // Standard buffer size for I/O operations

// File Control Block: Manages file state and buffering
typedef struct b_fcb
{
    char *buf;          // Memory buffer for file data
    int index;          // Current position within buffer
    int buflen;         // Number of valid bytes in buffer
    int filePosition;   // Current absolute position in file
    int fileSize;       // Total file size in bytes
    int fileDescriptor; // Low-level system file descriptor
} b_fcb;

// Global File Management Structures
b_fcb fcbArray[MAXFCBS];    // Array of file control blocks
int startup = 0;            // Initialization flag

// Initialize file system management structures
// Rationale: Ensures clean slate for file operations
void b_init()
{
    // Reset all file control blocks to default state
    for (int i = 0; i < MAXFCBS; i++)
    {
        // Null out all critical file management fields
        fcbArray[i] = (b_fcb) {
            .buf = NULL,
            .index = 0,
            .buflen = 0,
            .filePosition = 0,
            .fileSize = 0,
            .fileDescriptor = -1
        };
    }
    startup = 1;  // Mark system as initialized
}

// Locate an available file control block
// Returns: Index of free FCB or -1 if no space
b_io_fd b_getFCB()
{
    // Linear search for first unused file control block
    for (int i = 0; i < MAXFCBS; i++)
    {
        if (fcbArray[i].buf == NULL)
            return i;  // Found an available slot
    }
    return -1;  // No free file descriptors
}

// Open a file with buffered I/O capabilities
// Workflow:
// 1. Initialize system if needed
// 2. Allocate file control block
// 3. Open underlying file
// 4. Set up buffering
b_io_fd b_open(char *filename, int flags)
{
    // Ensure system is initialized
    if (startup == 0) b_init();

    // Attempt to get a file control block
    b_io_fd returnFd = b_getFCB();
    if (returnFd < 0)
        return -1;  // No available file descriptors

    // Attempt to open the actual file
    int lowLevelFd = open(filename, flags);
    if (lowLevelFd < 0)
        return -1;  // File open failed

    // Allocate buffer for file operations
    fcbArray[returnFd].buf = malloc(B_CHUNK_SIZE);
    if (fcbArray[returnFd].buf == NULL)
    {
        close(lowLevelFd);
        return -1;  // Memory allocation failed
    }

    // Determine file size
    int fileSize = lseek(lowLevelFd, 0, SEEK_END);
    lseek(lowLevelFd, 0, SEEK_SET);  // Reset to file start

    // Initialize file control block
    b_fcb *fcb = &fcbArray[returnFd];
    fcb->index = 0;
    fcb->buflen = 0;
    fcb->filePosition = 0;
    fcb->fileSize = fileSize;
    fcb->fileDescriptor = lowLevelFd;

    return returnFd;  // Return custom file descriptor
}

// Seek operation with buffer management
// Key Considerations:
// - Validate seek parameters
// - Update file position
// - Reset buffer state
int b_seek(b_io_fd fd, off_t offset, int whence)
{
    // Ensure system initialization
    if (startup == 0) b_init();

    // Validate file descriptor
    if ((fd < 0) || (fd >= MAXFCBS) || fcbArray[fd].buf == NULL)
        return -1;

    b_fcb *fcb = &fcbArray[fd];

    // Calculate new file position based on seek type
    int newPosition;
    switch(whence)
    {
        case SEEK_SET: newPosition = offset; break;
        case SEEK_CUR: newPosition = fcb->filePosition + offset; break;
        case SEEK_END: newPosition = fcb->fileSize + offset; break;
        default: return -1;  // Invalid seek type
    }

    // Validate new position bounds
    if (newPosition < 0 || newPosition > fcb->fileSize)
        return -1;

    // Update file state
    fcb->filePosition = newPosition;
    fcb->index = 0;      // Reset buffer index
    fcb->buflen = 0;     // Clear buffer contents

    return newPosition;
}


// Interface to read a buffer

// Filling the callers request is broken into three parts
// Part 1 is what can be filled from the current buffer, which may or may not be enough
// Part 2 is after using what was left in our buffer there is still 1 or more block
//        size chunks needed to fill the callers request.  This represents the number of
//        bytes in multiples of the blocksize.
// Part 3 is a value less than blocksize which is what remains to copy to the callers buffer
//        after fulfilling part 1 and part 2.  This would always be filled from a refill 
//        of our buffer.
//  +-------------+------------------------------------------------+--------+
//  |             |                                                |        |
//  | filled from |  filled direct in multiples of the block size  | filled |
//  | existing    |                                                | from   |
//  | buffer      |                                                |refilled|
//  |             |                                                | buffer |
//  |             |                                                |        |
//  | Part1       |  Part 2                                        | Part3  |
//  +-------------+------------------------------------------------+--------+

// Buffered read operation
// Strategy:
// 1. Validate file descriptor
// 2. Read data from buffer, refilling when necessary
// 3. Copy data to user's buffer
int b_read(b_io_fd fd, char *buffer, int count)
{
    // Ensure system initialization
    if (startup == 0) b_init();

    // Validate file descriptor
    if ((fd < 0) || (fd >= MAXFCBS) || fcbArray[fd].buf == NULL)
        return -1;

    b_fcb *fcb = &fcbArray[fd];
    int bytesRead = 0;

    while (count > 0)
    {
        // Refill buffer if empty
        if (fcb->index >= fcb->buflen)
        {
            fcb->index = 0;
            // Calculate how much to read (full chunk or remainder of file)
            int bytesToRead = (fcb->fileSize - fcb->filePosition > B_CHUNK_SIZE)
                                  ? B_CHUNK_SIZE
                                  : fcb->fileSize - fcb->filePosition;

            // Perform actual read from file
            fcb->buflen = read(fcb->fileDescriptor, fcb->buf, bytesToRead);
            fcb->filePosition += fcb->buflen;

            if (fcb->buflen <= 0)
                break;  // End of file or read error
        }

        // Copy data from internal buffer to user's buffer
        int bytesToCopy = (fcb->buflen - fcb->index > count)
                              ? count
                              : fcb->buflen - fcb->index;

        memcpy(buffer, fcb->buf + fcb->index, bytesToCopy);
        fcb->index += bytesToCopy;
        buffer += bytesToCopy;
        bytesRead += bytesToCopy;
        count -= bytesToCopy;
    }

    return bytesRead;  // Return total bytes read
}

// Buffered write operation
// Strategy:
// 1. Validate file descriptor
// 2. Write data to buffer
// 3. Flush buffer to file when full
int b_write(b_io_fd fd, char *buffer, int count)
{
    // Ensure system initialization
    if (startup == 0) b_init();

    // Validate file descriptor
    if ((fd < 0) || (fd >= MAXFCBS) || fcbArray[fd].buf == NULL)
        return -1;

    b_fcb *fcb = &fcbArray[fd];
    int bytesWritten = 0;

    while (count > 0)
    {
        // Calculate space left in buffer
        int spaceInBuffer = B_CHUNK_SIZE - fcb->index;
        int bytesToWrite = (spaceInBuffer > count) ? count : spaceInBuffer;

        // Copy data from user's buffer to internal buffer
        memcpy(fcb->buf + fcb->index, buffer, bytesToWrite);
        fcb->index += bytesToWrite;
        buffer += bytesToWrite;
        bytesWritten += bytesToWrite;
        count -= bytesToWrite;

        // Flush buffer if full
        if (fcb->index == B_CHUNK_SIZE)
        {
            // Write entire buffer to file
            if (write(fcb->fileDescriptor, fcb->buf, B_CHUNK_SIZE) != B_CHUNK_SIZE)
                return -1;  // Write error
            fcb->index = 0;  // Reset buffer index
        }
    }

    return bytesWritten;  // Return total bytes written
}

// Close file and clean up resources
// Steps:
// 1. Validate file descriptor
// 2. Free allocated memory
// 3. Close underlying file descriptor
// 4. Reset file control block
int b_close(b_io_fd fd)
{
    // Ensure system initialization
    if (startup == 0) b_init();

    // Validate file descriptor
    if ((fd < 0) || (fd >= MAXFCBS) || fcbArray[fd].buf == NULL)
        return -1;

    b_fcb *fcb = &fcbArray[fd];

    // Free allocated buffer
    free(fcb->buf);

    // Close the actual file
    close(fcb->fileDescriptor);

    // Reset file control block to initial state
    fcb->buf = NULL;
    fcb->index = 0;
    fcb->buflen = 0;
    fcb->filePosition = 0;
    fcb->fileSize = 0;
    fcb->fileDescriptor = -1;

    return 0;  // Successful closure
}

