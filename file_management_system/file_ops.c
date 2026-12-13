/**
 * @file file_ops.c
 * @brief implements file creation, delection, and open-file ops
 * 
 * Provides functions to support creation and deletion of files and 
 * subdirectories, open/close files, read/write file data, and change
 * current file position.
 * 
 * The open-file state tracks the file current accessed.
 * A helper function validates and collects a file's data-sector chain
 */

#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "simulated_disk.h"
#include "free_sector.h"
// only one file may be open at a time
OpenFileState openFileState = { false, -1, -1, '\0', 0 };

/**
 * @brief Collects a regular file's data-sector chain.
 *
 * Rejects invalid sector links and loops in the chain.
 *
 * @param firstSector First sector in the file's data chain.
 * @param dataSectors Array to store the collected sector numbers.
 * @param dataSectorCount Receives the number of sectors collected.
 * @return true if the chain is valid, false otherwise.
 */
static bool collectDataSectors(
    int firstSector,
    int dataSectors[NUM_SECTORS - 1],
    int *dataSectorCount)
{
    if (dataSectors == NULL || dataSectorCount == NULL) {
        return false; // invalid output
    }

    *dataSectorCount = 0; // resets the number of collected sectors
    int currentSector = firstSector;

    // walks the data-sector chain
    while (currentSector != 0) {
        if (currentSector < 1 ||
            currentSector >= NUM_SECTORS ||
            *dataSectorCount >= NUM_SECTORS - 1) {
            return false; // invalid link or chain is too long
        }

        // checks for a repeated sector, which means the chain has a cycle
        for (int i = 0; i < *dataSectorCount; i++) {
            if (dataSectors[i] == currentSector) {
                return false; // repeated sector means a cycle
            }
        }

        dataSectors[(*dataSectorCount)++] = currentSector;
        currentSector = sector[currentSector].data.frwdf; // advances to next sector
    }

    return true;
}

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
                    // openFileState updated
                    openFileState.isOpen = true;
                    openFileState.entrySector = sectorNum;
                    openFileState.entryIndex = i;
                    openFileState.mode = mode;
                    // moves byte position to end of the file to append writes
                    // Resets the INITIAL file position to 0 for mode I and U.
                    openFileState.position = mode == 'O' ?
                        sector[sectorNum].directory.dir[i].size : 0;
                    return true;
            }
        }
        sectorNum = sector[sectorNum].directory.frwd;
    } while (sectorNum != 0);
    return false;
}

/**
 * @brief 7.4 CLOSE ends access to the currently open file. 
 * 
 * Changed to closeFile() to avoid conflicting with POSIX
 * Additional file operations require another OPEN command.
 * resets openFileState
 * 
 * @return true if close successful; else false
 */
bool closeFile(void) {
    if (!openFileState.isOpen) {
        return false;
    }
     // openFileState updated
    openFileState.isOpen = false;
    openFileState.entrySector = -1;
    openFileState.entryIndex = -1;
    openFileState.mode = '\0';
    openFileState.position = 0;

    return true;
}
/**
 * @brief 7.7 changes the current byte position of the open file.
 * 
 * Rejects position that is outside of file size
 * 
 * @param int value from 0 to curren file size
 */
bool seek(int position) {
    if (!openFileState.isOpen) {
        return false; // file is not open so cannot seek()
    }

    int fileSize = // files size
        sector[openFileState.entrySector]
            .directory.dir[openFileState.entryIndex].size;
    if (position < 0 || position > fileSize) {
        return false; // position is outside of file size range
    }
     // openFileState updated
    openFileState.position = position;
    return true;
}

/**
 * @brief 7.6: writes printable bytes at the current position in the open file.
 *
 * Only files opened in O or U mode can be written. Additional data sectors
 * are allocated and linked when the write extends the file.
 *
 * @param numBytes Number of bytes to write from input.
 * @param input Null-terminated payload; leading spaces are preserved.
 * @return true if the write succeeds, false for invalid input or insufficient space.
 */
bool writeFile(int numBytes, const char *input) {
    // Require a writable open file and enough input bytes.
    if (!openFileState.isOpen ||
        (openFileState.mode != 'O' && openFileState.mode != 'U') ||
        input == NULL || numBytes < 0) {
        return false;
    }

    if (strlen(input) < (size_t)numBytes) {
        return false;
    }
    // WRITE input is restricted to printable, single-line text.
    for (int i = 0; i < numBytes; i++) {
        unsigned char byte = (unsigned char)input[i];
        if (byte < 32 || byte > 126) {
            return false;
        }
    }

    // Validate the open file's directory-entry location before indexing it.
    int entrySector = openFileState.entrySector;
    int entryIndex = openFileState.entryIndex;
    if (entrySector < 0 || entrySector >= NUM_SECTORS ||
        entryIndex < 0 || entryIndex >= DIR_ENTRIES) {
        return false;
    }

    // Ensure the position is within the file and the resulting size fits in short.
    int position = openFileState.position;
    int oldSize = sector[entrySector].directory.dir[entryIndex].size;
    if (sector[entrySector].directory.dir[entryIndex].type != 'U' ||
        position < 0 || oldSize < 0 || position > oldSize ||
        position > SHRT_MAX || numBytes > SHRT_MAX - position) {
        return false;
    }
    if (numBytes == 0) {
        // A zero-byte write leaves the file unchanged.
        return true;
    }

    // Round the target file size up to determine how many data sectors it needs.
    int endPosition = position + numBytes;
    int targetSize = endPosition > oldSize ? endPosition : oldSize;
    int dataCapacity = (int)sizeof sector[0].data.userdata;
    int requiredSectors =
        (targetSize + dataCapacity - 1) / dataCapacity;

    int dataSectors[NUM_SECTORS - 1];
    int dataSectorCount;
    int firstDataSector =
        sector[entrySector].directory.dir[entryIndex].link;
    if (!collectDataSectors(firstDataSector, dataSectors, &dataSectorCount)) {
        return false; // invalid chain
    }

    if (requiredSectors > NUM_SECTORS - 1) {
        return false;
    }

    // Reserve all needed sectors before changing the file's links.
    int reservedSectors[NUM_SECTORS - 1];
    int reservedCount = 0;
    while (dataSectorCount + reservedCount < requiredSectors) {
        int newSector = removeFreeSector();
        if (newSector == -1) {
            for (int i = 0; i < reservedCount; i++) {
                insertFreeSector(reservedSectors[i]);
            }
            return false;
        }
        reservedSectors[reservedCount++] = newSector;
    }

    int previousSector =
        dataSectorCount > 0 ? dataSectors[dataSectorCount - 1] : 0;
    // Initialize and append the reserved sectors to the file's data chain.
    for (int i = 0; i < reservedCount; i++) {
        int newSector = reservedSectors[i];
        memset(&sector[newSector], 0, sizeof sector[newSector]);
        sector[newSector].data.backf = previousSector;
        if (previousSector == 0) {
            sector[entrySector].directory.dir[entryIndex].link = newSector;
        } else {
            sector[previousSector].data.frwdf = newSector;
        }
        dataSectors[dataSectorCount++] = newSector;
        previousSector = newSector;
    }

    // Copy in chunks so each copy stays within one sector's data area.
    int bytesWritten = 0;
    while (bytesWritten < numBytes) {
        int filePosition = position + bytesWritten;
        int sectorIndex = filePosition / dataCapacity;
        int sectorOffset = filePosition % dataCapacity;
        int bytesInSector = dataCapacity - sectorOffset;
        int bytesRemaining = numBytes - bytesWritten;
        if (bytesInSector > bytesRemaining) {
            bytesInSector = bytesRemaining;
        }
        memcpy(&sector[dataSectors[sectorIndex]].data.userdata[sectorOffset],
               input + bytesWritten, (size_t)bytesInSector);
        bytesWritten += bytesInSector;
    }

    // Advance the position and grow the file size only when the write extends it.
    openFileState.position = endPosition;
    if (endPosition > oldSize) {
        sector[entrySector].directory.dir[entryIndex].size = (short)endPosition;
    }
    return true;
}

/**
 * @brief 7.2 Deletes a regular file or an empty subdirectory from the current directory.
 *
 * Returns allocated sectors to the free list and clears the directory entry.
 * The currently open file and nonempty directories cannot be deleted.
 *
 * @param name Name of the file or subdirectory to delete.
 * @return true if deleted, false if not found or not deletable.
 */
bool deleteFile(const char *name) {
    // validation of name
    if (name == NULL ||
        strlen(name) >= sizeof sector[0].directory.dir[0].name) {
        return false;
    }

    int parentSectors[NUM_SECTORS]; // array tracks visited sectors
    int parentSectorCount = 0;
    int parentSector = currentDirectory;
    do { // walks current directory
        if (parentSector < 0 || parentSector >= NUM_SECTORS ||
            parentSectorCount >= NUM_SECTORS) {
            return false; // validation check
        }
        for (int i = 0; i < parentSectorCount; i++) {
            if (parentSectors[i] == parentSector) {
                return false; // detects a loop in sector chain
            }
        }
        parentSectors[parentSectorCount++] = parentSector;

        for (int entryIndex = 0; entryIndex < DIR_ENTRIES; entryIndex++) {
            if (sector[parentSector].directory.dir[entryIndex].type == 'F' ||
                strcmp(sector[parentSector].directory.dir[entryIndex].name,
                       name) != 0) {
                continue; // skips entries that don't match
            }

            if (openFileState.isOpen &&
                openFileState.entrySector == parentSector &&
                openFileState.entryIndex == entryIndex) {
                return false; // protects the open file by rejecting delete
            }

            // saves an entry that is a match
            char type =
                sector[parentSector].directory.dir[entryIndex].type;
            int sectorsToFree[NUM_SECTORS - 1];
            int sectorsToFreeCount = 0;
            int firstSector =
                sector[parentSector].directory.dir[entryIndex].link;
            // match is a regular file
            if (type == 'U') {
                int fileSize =
                    sector[parentSector].directory.dir[entryIndex].size;
                if (fileSize < 0) {
                    return false;
                }

                int dataCapacity = (int)sizeof sector[0].data.userdata;
                int requiredSectors =
                    (fileSize + dataCapacity - 1) / dataCapacity;
                if (!collectDataSectors(firstSector, sectorsToFree,
                                        &sectorsToFreeCount)) {
                    return false; // invalid chain
                }
                if (sectorsToFreeCount < requiredSectors) {
                    return false; // reject incomplete data-sector chain
                }
            // if match is a directory
            } else if (type == 'D') {
                int directorySector = firstSector;
                if (directorySector < 1 || directorySector >= NUM_SECTORS) {
                    return false;
                }

                while (directorySector != 0) {
                    if (directorySector < 1 ||
                        directorySector >= NUM_SECTORS ||
                        sectorsToFreeCount >= NUM_SECTORS - 1) {
                        return false;  // too long or invalid data-sector chain
                    }
                    for (int i = 0; i < sectorsToFreeCount; i++) {
                        if (sectorsToFree[i] == directorySector) {
                            return false; // checks for cycles
                        }
                    }
                    sectorsToFree[sectorsToFreeCount++] = directorySector;

                    for (int i = 0; i < DIR_ENTRIES; i++) {
                        if (sector[directorySector].directory.dir[i].type != 'F') {
                            return false; // validates that directory is empty before deleting
                        }
                    }
                    directorySector =
                        sector[directorySector].directory.frwd;
                }
            } else {
                return false;
            }

            for (int i = 0; i < sectorsToFreeCount; i++) {
                insertFreeSector(sectorsToFree[i]);
            } // returns free sectors to the free-sector list

            // clearing directory entry
            sector[parentSector].directory.dir[entryIndex].type = 'F';
            memset(sector[parentSector].directory.dir[entryIndex].name, 0,
                   sizeof sector[parentSector].directory.dir[entryIndex].name);
            sector[parentSector].directory.dir[entryIndex].link = 0;
            sector[parentSector].directory.dir[entryIndex].size = 0;
            sector[parentSector].directory.free++;
            return true;
        }

        parentSector = sector[parentSector].directory.frwd;
    } while (parentSector != 0);

    return false;
}

/**
 * @brief 7.5 Prints up to numBytes from the open file to stdout.
 *
 * Only files opened in I or U mode can be read. The file position advances
 * by the number of bytes printed.
 *
 * @param numBytes Maximum number of bytes to print.
 * @return Number of bytes printed, 0 at EOF or for a zero-byte request,
 *         or -1 if the request, file state, sector chain, or output is invalid.
 */
int readFile(int numBytes) {
    // validation checks
    if (!openFileState.isOpen ||
        (openFileState.mode != 'I' && openFileState.mode != 'U') ||
        numBytes < 0) {
        return -1;
    }
     // Validate the open file's directory-entry location before indexing it.
    int entrySector = openFileState.entrySector;
    int entryIndex = openFileState.entryIndex;
    if (entrySector < 0 || entrySector >= NUM_SECTORS ||
        entryIndex < 0 || entryIndex >= DIR_ENTRIES) {
        return -1;
    }
    // Ensure file size and position are valid 
    int fileSize = sector[entrySector].directory.dir[entryIndex].size;
    int position = openFileState.position;
    if (sector[entrySector].directory.dir[entryIndex].type != 'U' ||
        fileSize < 0 || position < 0 || position > fileSize) {
        return -1;
    }
    if (numBytes == 0 || position == fileSize) {
        return 0; // ensures there are bytes to read
    }

    int bytesToRead = numBytes;
    if (bytesToRead > fileSize - position) {
        bytesToRead = fileSize - position;
    } // only reads remaining bytes

    // collects the file's data sectors
    int dataCapacity = (int)sizeof sector[0].data.userdata;
    int requiredSectors = (fileSize + dataCapacity - 1) / dataCapacity;
    int dataSectors[NUM_SECTORS - 1];
    int dataSectorCount;
    int firstDataSector =
        sector[entrySector].directory.dir[entryIndex].link;
    // Collect the file's data sectors, rejecting invalid links and cycles.
    if (!collectDataSectors(firstDataSector, dataSectors, &dataSectorCount)) {
        return -1; // invalid chain
    }
    if (dataSectorCount < requiredSectors) {
        return -1; // not enough sectors. chain is too short
    }

    int bytesRead = 0; // tracks bytes printed
    while (bytesRead < bytesToRead) {
        int filePosition = position + bytesRead;
        int sectorIndex = filePosition / dataCapacity;
        int sectorOffset = filePosition % dataCapacity;
        int bytesInSector = dataCapacity - sectorOffset;
        int bytesRemaining = bytesToRead - bytesRead;
        if (bytesInSector > bytesRemaining) {
            bytesInSector = bytesRemaining;
        }

        size_t bytesPrinted =
            fwrite(&sector[dataSectors[sectorIndex]].data.userdata[sectorOffset],
                   1, (size_t)bytesInSector, stdout); // prints this chunk
        bytesRead += (int)bytesPrinted;
        if (bytesPrinted != (size_t)bytesInSector) {
             // openFileState updated
            openFileState.position = position + bytesRead;
            return -1; // error code. not all bytes printed
        }
    }

    openFileState.position = position + bytesRead;
    return bytesRead;
}