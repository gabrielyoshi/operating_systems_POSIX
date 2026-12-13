/**
 * @file free_sector.c
 * @brief manages linked list of avail disk sectors
 * 
 * builds free-sector list, removes sectors for allocation,
 * returns released sectors to list.
 * 
 * Sector 0 is the root and excluded from ops. Releases lists when 
 * file system exits
 */

#include <stdlib.h>
#include "free_sector.h"
#include "disk_config.h"

/**
 * 5: Free-Sector Management
 * @brief node in a linked list of free disk sectors
 */
struct FreeSectorNode {
    int info; // free sector number
    struct FreeSectorNode *link; // points to next free sector node or NULL at end
};

typedef struct FreeSectorNode FreeSectorNode; // can use FreeSectorNode shorthand

static FreeSectorNode *freeSectorHead = NULL; // points to 1st node

/**
 * @brief builds free-sector list
 * 5 Free-Sector Management
 * adds node for each sector from 1 to NUM_SECTORS - 1 (root is occupied)
 * lis is in descending order
 */
void buildList(void) {
    releaseFreeList(); // safely releasing any existing list
    freeSectorHead = NULL; // marks end of the list
    for (int i = 1; i < NUM_SECTORS; i++) { // sector 0 never added
        FreeSectorNode *newNode = malloc(sizeof(*newNode)); // allocate node
        newNode->info = i; // initializes free sector number of node
        newNode->link = freeSectorHead; // places node at head
        freeSectorHead = newNode; // points to new head
    }
    // default 99 -> 98 -> ... -> 1 -> NULL
}

// Release dynamically allocated FreeList nodes
void releaseFreeList(void) {
    while (freeSectorHead != NULL) {
        FreeSectorNode *next = freeSectorHead->link;
        free(freeSectorHead);
        freeSectorHead = next;
    }
}

/**
 * @brief removes and returns the first available "free" sector
 * 
 * Removes head node from free-sector list
 * 
 * @return the sector number removed or -1 if list is empty
 */
int removeFreeSector(void) {
    if (freeSectorHead == NULL) return -1; // no free sectors
    // saving node
    FreeSectorNode *freeNode = freeSectorHead; 
    int freeSector = freeNode->info;
    freeSectorHead = freeNode->link; 
    free(freeNode); // prevents memory leak

    return freeSector;

}

/**
 * @brief adds sector number to free-sector list
 * 
 * Inserts new hode at head of LL of free sectors. Validates sector number
 * 
 * @param sector the sector number to add
 */
void insertFreeSector(int sector) {
    if (sector > NUM_SECTORS - 1 || sector < 1) return; // validity check of sector
    for (FreeSectorNode *current = freeSectorHead; current != NULL; current = current->link) {
        if (current->info == sector) return; // checks whether sector is in freeList
    }
    FreeSectorNode *newNode = malloc(sizeof *newNode); 
    newNode->info = sector; // stores sector in new node
    newNode->link = freeSectorHead; // newNode points to head of old head
    freeSectorHead = newNode; // new node becomes the new head
    
}