/**
 * @file main.c
 * @brief startup, command loop, and shutdown
 */
#include <stdio.h>
#include <string.h>
#include "command_parser.h"
#include "simulated_disk.h"

int main(void)
{
    if (!startupSizeTest()) return 1;

    initialize_disk();
    runCommandLoop();
    exitFileSystem();
    return 0;
}