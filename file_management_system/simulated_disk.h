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
extern int currentDirectory;  // sector number defined 
// file metadata table
extern union block sector[NUM_SECTORS];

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
bool cd(const char *name);
bool create(const char *name, char type); // type is 'U' or 'D'

void exitFileSystem(void);

#endif
