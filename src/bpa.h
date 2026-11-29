#ifndef BPA_H
#define BPA_H

#pragma pack(__push,1)
struct BpaEntry {
    char name[13];
    int size;
};
#pragma pack(__pop)

extern struct BpaEntry bpa_directory[255];
extern struct BpaEntry required_game_files[14];
extern struct BpaEntry optional_animation_files[3];

#endif
