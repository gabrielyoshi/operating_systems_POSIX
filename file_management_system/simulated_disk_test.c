/**
 * @file simulated_disk_test.c
 * @brief tests for filesystem behavior
 * 
 * testing for various file system operations
 */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define TESTING
#include "simulated_disk.h"
#include "free_sector.h"

/**
 * @brief validates size of structures
 * 
 * asserts directory is 20 bytes, block is 512 bytes, and
 * full sector array is 51,200 bytes
 */
void test_sizes(void)
{
    assert(sizeof(sector[0].directory.dir[0]) == 20);
    assert(sizeof(union block) == 512);
    assert(sizeof(sector) == 51200);
}

/**
 * @brief verifies initialization sets up root directory
 * 
 * Checks root sector's directory struct fields 
 * and directory-entry struct
 */
void test_initialization(void)
{
    initialize_disk();
    // root sector
    assert(sector[0].directory.back == 0);
    assert(sector[0].directory.frwd == 0);
    assert(sector[0].directory.free == DIR_ENTRIES);
    assert(currentDirectory == 0);

    for (int i = 0; i < DIR_ENTRIES; i++) {
        assert(sector[0].directory.dir[i].type == 'F');
        assert(sector[0].directory.dir[i].link == 0);
        assert(sector[0].directory.dir[i].size == 0);
    }
}

/**
 * @brief verifies free list contains each non-root sector once.
 * 
 * Removes every sector, checks validity/uniqueness of each sector,
 * confirms empty free list 
 */
void test_free_list(void)
{
    initialize_disk();

    bool seen[NUM_SECTORS] = { false }; // remembers tested sector

    for (int i = 0; i < NUM_SECTORS - 1; i++) {
        int found = removeFreeSector(); // removes 1 free sector
        assert(found > 0 && found < NUM_SECTORS); // validates removed sector
        assert(!seen[found]); // fails if sector appears again
        seen[found] = true; // records tested sector
    }

    assert(removeFreeSector() == -1); // fails if free list is not empty
}

/**
 * @brief verifies root() sets current directory to root sector.
 */
void test_root(void)
{
    initialize_disk();
    currentDirectory = 42; // setting to non-zero sector
    root();

    assert(currentDirectory == 0);
}

void test_cd(void)
{
    initialize_disk();

    strcpy(sector[0].directory.dir[0].name, "DOCS");
    sector[0].directory.dir[0].type = 'D';
    sector[0].directory.dir[0].link = 3;
    sector[0].directory.dir[0].size = 0;

    assert(cd("DOCS") == true);
    assert(currentDirectory == 3);

    currentDirectory = 0;
    assert(cd("missing") == false);
}

void test_dir(void){
    initialize_disk();

    assert(create('U', "NOTES"));
    sector[0].directory.dir[0].size = 7;

    assert(create('D', "DOCS"));

    // validates 'REPORT' is placed in directory chain
    int continuation = removeFreeSector();
    assert(continuation > 0);
    initializeDirectory(continuation, 0, 0);
    sector[0].directory.frwd = continuation;

    strcpy(sector[continuation].directory.dir[0].name, "REPORT");
    sector[continuation].directory.dir[0].type = 'U';
    sector[continuation].directory.dir[0].size = 12;
    sector[continuation].directory.free--;

    dir(); // inspect in terminal

}

/**
 * @brief Tests create() name validation and directory-chain extension.
 * 
 * Validates long name is rejected and creating file extends a full directory
 * chain with correct back link
 */
void test_create(void){
    initialize_disk();

    assert(create('U', "morethan8") == false);

    // Duplicate names in the same directory must be rejected. 
    assert(create('U', "DUP") == true);
    assert(create('D', "DUP") == false);

    initialize_disk(); // reset
    int tail = removeFreeSector();
    initializeDirectory(tail, 0, 0);
    sector[0].directory.frwd = tail; // points root to free sector '99'
    // marks every entry in sector[0] and sector[tail] as regular files 
    // simulating a full directory
    for (int i = 0; i < DIR_ENTRIES; i++) {
        sector[0].directory.dir[i].type = 'U';
        sector[tail].directory.dir[i].type = 'U';
    }
    sector[0].directory.free = 0; // full
    sector[tail].directory.free = 0; // full
    // should append after tail since root and tail sectors full
    assert(create('U', "NEWTEST")); 

    int appended = sector[tail].directory.frwd;
    assert(appended > 0 && appended < NUM_SECTORS); // validates append
    assert(sector[appended].directory.back == tail); // validates back link

    // Testing Successful subdirectory creation and can be entered with cd()
    initialize_disk();
    assert(create('D', "DOCS"));

    int childSector = sector[0].directory.dir[0].link; // should be 99
    assert(sector[0].directory.dir[0].type == 'D');
    assert(childSector > 0 && childSector < NUM_SECTORS);
    assert(sector[childSector].directory.free == DIR_ENTRIES);
    assert(sector[childSector].directory.frwd == 0);

    assert(cd("DOCS"));
    assert(currentDirectory == childSector);
}

void test_open(void){
    initialize_disk();
    assert(create('U', "A")); // creates file "A"
    assert(create('U', "B")); // creates file "B"
    assert(create('D', "DOCS")); // creates directory "D"
    sector[0].directory.dir[0].size = 37; // artificially sets "A" size

    assert(openFile('I', "A"));
    assert(openFileState.position == 0); // Set the initial file position to 0 for I 
    openFileState.isOpen = false; // close() isn't implemented yet

    assert(openFile('O', "A"));
    assert(openFileState.position == 37); // checks position of "A"
    openFileState.isOpen = false;

    assert(openFile('U', "A")); // Set the initial file position to 0 for U. 
    assert(openFileState.position == 0);
    openFileState.isOpen = false;

    assert(!openFile('X', "A")); // mode X doesn't exist
    assert(!openFile('I', NULL)); // null name fails
    assert(!openFile('I', "MISSING")); // entry doesn't exist
    assert(!openFile('I', "DOCS")); // directories can't be opened
    assert(!openFileState.isOpen);

    assert(openFile('I', "A"));
    assert(!openFile('O', "B")); // file "A" is open
    assert(openFileState.entryIndex == 0); // "A" still open
    openFileState.isOpen = false;
}

void test_close(void) {
    initialize_disk();
    openFileState = (OpenFileState) {
        .isOpen = false,
        .entrySector = -1,
        .entryIndex = -1,
        .mode = '\0',
        .position = 0
    };

    assert(!closeFile()); // all files closed
    assert(create('U', "A"));
    assert(create('U', "B"));
    assert(openFile('I', "A"));
    assert(closeFile()); // closes "A"

    assert(!openFileState.isOpen);
    assert(openFileState.entrySector == -1);
    assert(openFileState.entryIndex == -1);
    assert(openFileState.mode == '\0');
    assert(openFileState.position == 0);

    assert(openFile('O', "B"));
    assert(closeFile());
}

void test_seek(void)
{
    initialize_disk();
    openFileState = (OpenFileState) {
        .isOpen = false,
        .entrySector = -1,
        .entryIndex = -1,
        .mode = '\0',
        .position = 0
    };

    assert(!seek(0)); // no file is open
    assert(create('U', "A"));
    sector[0].directory.dir[0].size = 600; // value from assignment
    assert(openFile('I', "A"));

    assert(seek(0));
    assert(openFileState.position == 0);
    assert(seek(600)); // EOF is a valid position
    assert(openFileState.position == 600);
    assert(seek(504)); // first byte of the second data sector
    assert(openFileState.position == 504);

    assert(!seek(-1));
    assert(openFileState.position == 504);
    assert(!seek(601));
    assert(openFileState.position == 504);
    assert(sector[0].directory.dir[0].size == 600);

    assert(closeFile());
}
void test_write(void)
{
    initialize_disk();
    openFileState = (OpenFileState) {
        .isOpen = false,
        .entrySector = -1,
        .entryIndex = -1,
        .mode = '\0',
        .position = 0
    };

    assert(create('U', "A"));
    assert(openFile('O', "A"));
    assert(writeFile(5, "HELLO"));
    assert(writeFile(6, " WORLD"));

    int entrySector = openFileState.entrySector;
    int entryIndex = openFileState.entryIndex;
    int firstDataSector =
        sector[entrySector].directory.dir[entryIndex].link;

    assert(firstDataSector > 0 && firstDataSector < NUM_SECTORS);
    assert(openFileState.position == 11);
    assert(sector[entrySector].directory.dir[entryIndex].size == 11);
    assert(memcmp(sector[firstDataSector].data.userdata,
                  "HELLO WORLD", 11) == 0);
    assert(closeFile());
}
void test_read(void)
{
    initialize_disk();
    assert(create('U', "A"));
    assert(openFile('O', "A"));
    assert(writeFile(5, "HELLO"));
    assert(writeFile(6, " WORLD"));
    assert(closeFile());

    assert(openFile('I', "A"));
    assert(readFile(100) == 11);
    putchar('\n');
    assert(openFileState.position == 11);
    assert(sector[0].directory.dir[0].size == 11);
    assert(closeFile());
}
void test_delete(void)
{
    initialize_disk();
    assert(create('U', "A"));
    assert(deleteFile("A"));
    assert(sector[0].directory.dir[0].type == 'F');
    assert(sector[0].directory.dir[0].name[0] == '\0');
    assert(sector[0].directory.free == DIR_ENTRIES);
}

int main(void)
{
    test_sizes();
    test_initialization();
    test_free_list();
    test_root();
    test_cd();
    
    test_dir();
    test_create();
    test_open();
    test_close();
    test_seek();
    test_write();
    test_read();
    test_delete();

    releaseFreeList();
    puts("All tests passed.");
    return 0;
}
