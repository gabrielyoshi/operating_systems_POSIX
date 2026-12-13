#include "simulated_disk.h"

int main(void)
{
    if (!startupSizeTest()) return 1;

    initialize_disk();
    exitFileSystem();
    return 0;
}