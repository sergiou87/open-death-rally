#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bpa.h"
#include "drally.h"

#ifdef FILE_CHECK_DATA
struct BpaEntry required_game_files[14] = {
    {"ENGINE.BPA", 387193},
    {"IBFILES.BPA", 85989},
    {"MENU.BPA", 3168933},
    {"MUSICS.BPA", 5726559},
    {"TR0.BPA", 337303},
    {"TR1.BPA", 321394},
    {"TR2.BPA", 294365},
    {"TR3.BPA", 345851},
    {"TR4.BPA", 260466},
    {"TR5.BPA", 431992},
    {"TR6.BPA", 359368},
    {"TR7.BPA", 417431},
    {"TR8.BPA", 253202},
    {"TR9.BPA", 427555}
};

struct BpaEntry optional_animation_files[3] = {
    {"SANIM.HAF", 21516352},
    {"ENDANI.HAF", 3796331},
    {"ENDANI0.HAF", 7193340}
};
#else
void check_game_files(void)
{
    char filename[256];
    int file;
    long length;

    for (file = 0; file < 14; ++file) {
        length = get_file_length(required_game_files[file].name);
        if (length < 1) {
            printf("\nDEATH RALLY ERROR: File %s is not found!\n", required_game_files[file].name);
            printf("Please consult DRHELP.EXE for more information on how to resolve this problem.\n");
            restore_keyboard();
            shutdown_runtime();
            exit(0x70);
        }
        if (length != required_game_files[file].size) {
            printf("\nDEATH RALLY ERROR: File %s is not in original form!\n", required_game_files[file].name);
            printf("Please consult DRHELP.EXE for more information on how to resolve this problem.\n");
            restore_keyboard();
            shutdown_runtime();
            exit(0x70);
        }
    }

    data_source_kind = 2;
    strcpy(filename, archive_directory);
    strcat(filename, optional_animation_files[0].name);
    if (get_file_length(filename) < 1)
        data_source_kind = 1;
    for (file = 0; file < 3; ++file) {
        strcpy(filename, "");
        if (data_source_kind == 2)
            strcat(filename, archive_directory);
        strcat(filename, optional_animation_files[file].name);
        length = get_file_length(filename);
        if (length > 0 && length != optional_animation_files[file].size) {
            printf("\nDEATH RALLY ERROR: File %s is not in original form!\n", optional_animation_files[file].name);
            printf("Please consult DRHELP.EXE for more information on how to resolve this problem.\n");
            restore_keyboard();
            shutdown_runtime();
            exit(0x70);
        }
    }
}
#endif
