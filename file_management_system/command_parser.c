/**
 * @file command_parser.c
 * @brief parses and executes interactive file-system commands.
 * 
 * reads command from input, maps these commands to corresponding
 * file-system ops, validates commands and reports unsuccessful ones
 */

#include <stdio.h>
#include <string.h>
#include "command_parser.h"
#include "simulated_disk.h"

void runCommandLoop(void)
{
        char line[512];
    while (fgets(line, sizeof line, stdin) != NULL) { // gets one line of input (incl newline)
        line[strcspn(line, "\r\n")] = '\0'; // replaces newline with null

        // parser for file management system
        if (line[0] == '\0') continue; // separates input lines

        if (strcmp(line, "EXIT") == 0) break; 

        if (strcmp(line, "ROOT") == 0) { // sets current directory to 0
            root();
            continue;
        }
        if (strcmp(line, "DIR") == 0) {
            dir();
            continue;
        }
        // CREATE
        char type;
        char name[9];
        char extra; // extra %c lets parser reject trailing arguments
        // CREATE U A tranlates to create (type, name). 
        if (sscanf(line, "CREATE %c %8s %c", &type, name, &extra) == 2) {
            if (!create(type, name)) {
                fprintf(stderr, "CREATE failed\n");
            }
            continue;
        }
        char mode;
        // OPEN I A  translates to openFile (mode, name) in my implementation
        // extra %c lets parser reject trailing arguments
        if (sscanf(line, "OPEN %c %8s %c", &mode, name, &extra) == 2) {
            if (!openFile(mode, name)) {
                fprintf(stderr, "OPEN failed\n");
            }
            continue;
        }
        // SEEK 600 translates to seek(position)
        int position;
        if (sscanf(line, "SEEK %d %c", &position, &extra) == 1) {
            if (!seek(position)) {
                fprintf(stderr, "SEEK failed\n");
            }
            continue;
        }
        // READ 100 translates to read(bytecount)
        int byteCount;
        if (sscanf(line, "READ %d %c", &byteCount, &extra) == 1) {
            int bytesRead = readFile(byteCount);
            if (bytesRead < 0) {
                fprintf(stderr, "READ failed\n");
            } else if (bytesRead > 0) {
                putchar('\n');
            }
            continue;
        }
        // WRITE 5 HELLO tranlsates to write(byte, string input)
        if (strncmp(line, "WRITE ", 6) == 0) {
            int byteCount;
            int payloadStart;
            // reject negative byteCount, empty strings or no valid byteCount assigned
            if (sscanf(line, "WRITE %d%n", &byteCount, &payloadStart) != 1 ||
            byteCount < 0 || line[payloadStart] != ' ') {
                fprintf(stderr, "Invalid WRITE command\n");
                continue;
            }
            const char *payload = line + payloadStart + 1;
            if (!writeFile(byteCount, payload)) {
                fprintf(stderr, "WRITE failed\n");
            }
            continue;
        }
        // CLOSE
        if (strcmp(line, "CLOSE") == 0) {
            if (!closeFile()) {
                fprintf(stderr, "CLOSE failed\n");
            }
            continue;
        }
        // DELETE A translates to deleteFile(string name)
        if (sscanf(line, "DELETE %8s %c", name, &extra) == 1) {
            if (!deleteFile(name)) {
                fprintf(stderr, "DELETE failed\n");
            }
            continue;
        }
        // CD DOCS
        if (sscanf(line, "CD %8s %c", name, &extra) == 1) {
            if (!cd(name)) {
                fprintf(stderr, "CD failed\n");
            }
            continue;
        }

        fprintf(stderr, "Unknown command: %s\n", line);
    }
}