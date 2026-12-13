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

void test_dir(void){}

/**
 * @brief Tests create() name validation and directory-chain extension.
 * 
 * Validates long name is rejected and creating file extends a full directory
 * chain with correct back link
 */
void test_create(void){
    initialize_disk();

    assert(create("morethan8", 'U') == false);

    // Duplicate names in the same directory must be rejected. 
    assert(create("DUP", 'U') == true);
    assert(create("DUP", 'D') == false);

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
    assert(create("NEWTEST", 'U')); 

    int appended = sector[tail].directory.frwd;
    assert(appended > 0 && appended < NUM_SECTORS); // validates append
    assert(sector[appended].directory.back == tail); // validates back link
}

void test_open(void){}
void test_close(void){}
void test_seek(void){}
void test_write(void){}
void test_read(void){}
void test_delete(void){}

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
