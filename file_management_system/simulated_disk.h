#ifndef SIMULATED_DISK_H
#define SIMULATED_DISK_H

#include <stdbool.h>
#include "disk_config.h"

// Type definitions
// simulated disk storage
union block { // 512 bytes holds directory or data
    struct{ /* 3.1 directory layout */ // block indices 4 bytes each
        int back; // previous sector in same directory
        int frwd; // next sector num in same directory
        int free; // num of unused entries among 25
        struct {
            // U: regular file, D: subdirectory, F:unused entry.
            char type; // entry type 1 byte
            char name[9]; // 9 bytes
            int link; // 4 bytes
            short size; // 2 bytes + 4 bytes of padding
        } dir[DIR_ENTRIES]; // each entry 20 bytes * 25 entries = 500 bytes
    } directory; // 3.3: total 500 + 12 bytes
    struct { /* 3.2 file-data layout */
        int backf; // file-data indices 4 bytes each
        int frwdf;
        char userdata[504]; // file contents
    } data; // 3.3: 512 bytes
};
// global state variables
// INVARIANT: sector index is always first sector in current directory's chain
extern int currentDirectory;  // sector number defined 
// file metadata table
extern union block sector[NUM_SECTORS];

typedef struct {
    bool isOpen;
    int entrySector; // directory entry
    int entryIndex; // directory entry
    char mode; // 'I', 'O', or 'U'
    int position; // byte offset within an open file
} OpenFileState;

/**
 * @brief tracks state of currently open file
 * 
 * Stores file directory entry, access mode, and current position.
 * When isOpen is false, no file is open.
 */
extern OpenFileState openFileState;

// startup function prototypes
/**
 * @brief Initializes the simulated disk and root directory.
 *
 * Validates the disk layout, initializes the root sector, builds the
 * free-sector list, and sets the current directory to the root.
 */
void initialize_disk(void);
bool startupSizeTest(void);
void initializeDirectory(int sectorNumber, int back, int forward);
void root(void);
void dir(void);
bool cd(const char *name);
/**
 * @brief 7.9 create a regular file or subdirectory in current directory
 * 
 * Reject invalid types, long and duplicate names.
 * Extends current directory's sector chain if no free entries
 * 
 * @param type 'U' for file, 'D' for directory.
 * @param name name for new entry (max 8 characters)
 * @return true if created, false if invalid input, dup name, or not enough free sectors
 */
bool create(char type, const char *name);
bool openFile(char mode, const char *name);
bool closeFile(void);
bool seek(int position);
bool writeFile(int numBytes, const char *input);
int readFile(int numBytes);
bool deleteFile(const char *name);

void exitFileSystem(void);

#endif
