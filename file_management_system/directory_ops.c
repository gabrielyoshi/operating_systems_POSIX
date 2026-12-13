/**
 * @file directory_ops.c
 * @brief implement directory navigation and listing ops
 * 
 * functions return root directory, display entries in current
 * directory, and change into a name subdirectory
 */

#include <string.h>
#include "simulated_disk.h"
#include <stdio.h>

/**
 * @brief sets currentDirectory to root (sector 0)
 */
void root(void) {
    currentDirectory = 0;
}

/**
 * @brief 7.1 displays the names and types of all occupied entries 
 * in the current directory and the sizes of regular files.
 * 
 * skips entries of type 'F'; 
 */
void dir(void) {
    int sectorNum = currentDirectory;

    do {
        for (int i = 0; i < DIR_ENTRIES; i++) {
            char type = sector[sectorNum].directory.dir[i].type;

            if (type == 'F') {
                continue; // skip 'F' entries
            }

            printf("%s %c", sector[sectorNum].directory.dir[i].name, type);
            if (type == 'U') {// prints size IF regular file
                printf(" %d", sector[sectorNum].directory.dir[i].size);
            }
            putchar('\n');
        }
        sectorNum = sector[sectorNum].directory.frwd; // moves onto next sector
    } while (sectorNum != 0);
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
