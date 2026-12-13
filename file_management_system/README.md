# File Management System

A small simulated filesystem written in C to learn operating system concepts.

## Current progress
- Disk Organization:
-- Simulated disk: 100 blocks (0 to 99) of 512 bytes each
-- Sector 0 reserved root directory
-- Sectors 1-99 initially free; later allocated files, subdirectories, or extension of directory 
- File metadata table in struct and free-space bitmap list of bool
- Metadata initialization and file listing
- A sample metadata entry for testing the listing function

## Planned features

- Create File and store its metadata.
- Delete File and release its allocated blocks.
- Open/Close Files
- Read/Write Files into allocated disk blocks.
- Support subdirectories
- List Files (ls): file names, sizes, and allocated blocks.
- Disk Allocation: linked allocation
- Bitmap-based free-space management

# Implementations
- C Structures: union, arrays, pointers, and linked lists
- Standard C library for input, output, memory allocation, and string handling

## Written Formal Report
- Abstract, Introduction, Body, Conclusion
  - Description of a general file management system
    - Example of modern file management system
      - Research and comparison of other file systems
      - File system used in Mac, PCs, and flash drive
      - Process of copying one file system into another file system (information loss, 
  - Description of file management system implemented in submission
  - Conclusion: Learnings
