#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "disk_config.h"
#include "free_sector.h"
#include "simulated_disk.h"

int currentDirectory;
union block sector[NUM_SECTORS];
/**
 * @brief Per 3.3, validates structure sizes
 * 
 * Prints problem if size check fails
 * 
 * @return boolean: T if sizes match 512 bytes
 */
bool startupSizeTest(void) {
    if (sizeof(sector[0].directory.dir[0]) != 20 ||
    sizeof(union block) != 512 || 
    sizeof(sector) != 51200) { // validates 100 sectors
        fprintf(stderr, "Invalid disk structure size.\n");
        return false;
    }
    return true;
}

/**
 * @brief initializes root directory in sector[0]
 */
void initialize_disk(void){
    // does not continue with incorrect disk layout
    if (!startupSizeTest()) return;
    // 4: initialize reserved root directory in sector[0]
    initializeDirectory(0, 0, 0);
    // initialize FreeList
    buildList();
    currentDirectory = 0;
}

/**
 * @brief initializes a directory
 * 
 * Sets directory's links, marks all entry types unused, clears 
 * each entry's name, link, and size. 
 * 
 * @param sectorNumber Index of the sector to initialize
 * @param back previous-sector index
 * @param forward next-sector index
 * 
 * @pre sector index must be valid in 'sector'
 */
void initializeDirectory(int sectorNumber, int back, int forward) {
    sector[sectorNumber].directory.back = back;
    sector[sectorNumber].directory.frwd = forward;
    sector[sectorNumber].directory.free = DIR_ENTRIES;

    for (int i = 0; i < DIR_ENTRIES; i++) {
        sector[sectorNumber].directory.dir[i].type = 'F';
        sector[sectorNumber].directory.dir[i].name[0] = '\0'; // null char end of c-string
        sector[sectorNumber].directory.dir[i].link = 0;
        sector[sectorNumber].directory.dir[i].size = 0;
    }
}

/**
 * @brief sets currentDirectory to root (sector 0)
 */
void root(void) {
    currentDirectory = 0;
}

void dir(void) {

}

/**
 * @brief 7.9: changes current directory to a named subdirectory
 * 
 * Searches current directory's sector for matching type 'D' entry.
 * If found, update current directory to entry's sector number.
 * 
 * @param name Name of subdirectory to enter.
 * @return true if found; else false
 */
bool cd(const char *name) {
    int sectorNum = currentDirectory; 
    // Assumes currentDirectory is the first sector; frwd links any continuation
    // sectors, and 0 marks the end of the chain. This search doesn't follow back.
    do { 
        for (int i = 0; i < DIR_ENTRIES; i++) { // loops through 25 directory entries
            // strcmp returns 0 for equal strings. fields declared in header file
            if (strcmp(sector[sectorNum].directory.dir[i].name, name) == 0 &&
                sector[sectorNum].directory.dir[i].type == 'D') {
                currentDirectory = sector[sectorNum].directory.dir[i].link;
                return true;
            }
        }
        // advances sectorNum to next sector
        sectorNum = sector[sectorNum].directory.frwd;
    } while (sectorNum != 0); // "0" means no next directory sector
    return false;
}

void open(void) {

}

void close(void) {

}

void seek(void) {

}

void write(void) {

}

void read(void) {

}

void delete(void) {

}

void exitFileSystem(void) {
    releaseFreeList();
}
