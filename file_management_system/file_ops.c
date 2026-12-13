#include <string.h>
#include "simulated_disk.h"
#include "free_sector.h"
// only one file may be open at a time
OpenFileState openFileState = { false, -1, -1, '\0', 0 };
/**
 * @brief 7.1 create a regular file or subdirectory in current directory
 * 
 * Reject invalid types, long and duplicate names.
 * Extends current directory's sector chain if no free entries
 * 
 * @param type 'U' for file, 'D' for directory.
 * @param name name for new entry (max 8 characters)
 * @return true if created, false if invalid input, dup name, or not enough free sectors
 */
bool create(char type, const char *name) {
    if (name == NULL || (type != 'U' && type != 'D')) return false;
    if (strlen(name) >= sizeof sector[0].directory.dir[0].name) return false;

    int sectorNum = currentDirectory;
    int lastSector = currentDirectory;
    int freeEntrySector = -1; // sentinel to mark sector of freeEntry
    int freeEntryIndex = -1; // sentinel to mark index of freeEntry
    // walking current directory's sector chain
    do {
        for (int i = 0; i < DIR_ENTRIES; i++) {
            if (sector[sectorNum].directory.dir[i].type != 'F' &&
                strcmp(sector[sectorNum].directory.dir[i].name, name) == 0) {
                return false; // duplicate name found
            }
            if (freeEntrySector == -1 &&  // free sector found!
                sector[sectorNum].directory.dir[i].type == 'F') {
                freeEntrySector = sectorNum; // saves free sector number
                freeEntryIndex = i; // saves free directory entry index
            }
        }
        lastSector = sectorNum; // saves chain's tail
        sectorNum = sector[sectorNum].directory.frwd; // advances to next sector
    } while (sectorNum != 0);

    // Reserving two secttors before linking since a full parent creating 
    // a directory needs 2 sectors. 
    int extensionSector = -1;
    int childSector = -1;

    // Reserve child sector first if creating a directory
    if (type == 'D') {
        childSector = removeFreeSector();
        if (childSector == - 1) return false; // no more free sectors
    }
    // Reserve a parent extension sector if directory has no free entry
    if (freeEntrySector == -1) {
        extensionSector = removeFreeSector();
        if (extensionSector == -1) { // no additional free sectors
            // give back reserved child sector
            if (childSector != -1) {insertFreeSector(childSector);}
            return false; // no more free sectors
        }
    }
    // both sectors reserved here so update directory chain
    if (extensionSector != -1) {
        // starts its own chain
        initializeDirectory(extensionSector, lastSector, 0);
        sector[lastSector].directory.frwd = extensionSector;
        freeEntrySector = extensionSector;
        freeEntryIndex = 0;
    }
    // new directory's first sector
    if (type == 'D') {
        initializeDirectory(childSector, 0, 0);
    }
    // stores file name
    strcpy(sector[freeEntrySector].directory.dir[freeEntryIndex].name, name);
    sector[freeEntrySector].directory.dir[freeEntryIndex].type = type;
    // sets link to childSector if new directory, else 0
    sector[freeEntrySector].directory.dir[freeEntryIndex].link = 
        (type == 'D') ? childSector : 0;
    sector[freeEntrySector].directory.dir[freeEntryIndex].size = 0;
    // one less free entry
    sector[freeEntrySector].directory.free--;
    return true; // new directory created
}

/**
 * @brief 7.3 makes a regular file available for reading/writing
 * 
 * used "openFile" to avoid conflict with open() in POSIX
 * 
 * @param mode I permits reading, O permits writing, U permits both
 * @param name name of the regular file
 */
bool openFile(char mode, const char *name) {
    // Validation checks
    if (openFileState.isOpen) return false;
    if (name == NULL) return false;
    if (mode != 'I' && mode != 'O' && mode != 'U') return false;

    int sectorNum = currentDirectory;
    // traverse directory sector chain to find 'name'
    do {
        for (int i = 0; i < DIR_ENTRIES; i++) { // loops through 25 directory entries
            // strcmp returns 0 for equal strings. fields declared in header file
            if (strcmp(sector[sectorNum].directory.dir[i].name, name) == 0 &&
                sector[sectorNum].directory.dir[i].type != 'F') {
                    if (sector[sectorNum].directory.dir[i].type != 'U') {
                        return false; // directory not a regular file. must not open.
                    }
                    openFileState.isOpen = true;
                    openFileState.entrySector = sectorNum;
                    openFileState.entryIndex = i;
                    openFileState.mode = mode;
                    // moves byte position to end of the file to append writes
                    // Set the initial file position to 0 for I and U.
                    openFileState.position = mode == 'O' ?
                        sector[sectorNum].directory.dir[i].size : 0;
                    return true;
            }
        }
        sectorNum = sector[sectorNum].directory.frwd;
    } while (sectorNum != 0);
    return false;
}

void close(void) {

}

void seek(void) {

}

void write(void) {

}

void read(void) {

}