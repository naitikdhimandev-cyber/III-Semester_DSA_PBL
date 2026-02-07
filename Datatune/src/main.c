#include <stdio.h>
#include <stdlib.h>
#include "gui.h"

/* Main entry point: initializes and launches GUI */

int main(int argc, char **argv) {
    printf("Starting DataTune Music Manager...\n");
    return gui_start(argc, argv);
}
