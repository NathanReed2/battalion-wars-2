// The file reader (cVariationFileProvider). The name table after it is cMusicPlaylist.
#include "game/cVariationFileProvider.h"
#include "game/gamefile_calls.h"
#include "game/net/libc.h"
#include "game/cGameFile.h"

extern "C" int sprintf(char* buffer, const char* format, ...);

cVariationFileProvider::cVariationFileProvider() {}

cVariationFileProvider::~cVariationFileProvider() {}

int cVariationFileProvider::getDirectory(char* directory, const char* base, int index) {
    strcpy(directory, "/");
    return 1;
}

int cVariationFileProvider::getFileName(char* file, const char* base, int index) {
    unsigned long length = strlen(base);
    if (length < 2) {
        return 0;
    }
    strcpy(file, base);
    sprintf(&file[length - 2], "%02d.adp", index + 1);
    return 1;
}

int cVariationFileProvider::getPath(char* directory, char* file, const char* base, int index) {
    if (getDirectory(directory, base, index)) {
        if (getFileName(file, base, index)) {
            return 1;
        }
    }
    return 0;
}

int cVariationFileProvider::countVariations(const char* base, int* largest) {
    char directory[0x100];
    char file[0x100];
    int count = 0;
    int index = 0;
    *largest = 0;
    if (!getDirectory(directory, base, 0)) {
        return -1;
    }
    int stop = 0;
    for (;;) {
        getFileName(file, base, index + 1);
        int size = getDiscFileSize(directory, file);
        if (size < 0) {
            break;
        }
        if (size & 0x1F) {
            stop = 1;
        } else if (!stop) {
            if ((u32)*largest > (u32)size) {
                size = *largest;
            }
            *largest = size;
            count++;
        }
        index++;
    }
    return count;
}
