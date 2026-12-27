
#include "praygcdb.h"
#include "common_types.h"
#include "gamecontroller_db_txt.h"
#include "logging_facade.h"
#include "raylib.h"
#include "tmem.h"
#include <stdio.h>

/**
 * @brief Load game controller db mapping into raylib
 *
 * @return RC_OK if successful
 *         RC_ERROR if failed to set the mapping
 */
rc_t prayLoadGameControllerDB()
{
    return SetGamepadMappings(gamecontroller_db_txt) == 0 ? RC_OK : RC_ERROR;
}

/**
 * @brief load game controller db from a text file
 *
 * @param[[in]] filepath filepath to gamecontrollerdb.txt
 * @return RC_OK if successful
 *         RC_NOT_FOND if can't open file
 *         RC_MEM_ALLOC_ERROR if can't allocate memory
 *         RC_ERROR if failed to read the file or set the mapping
 */
rc_t prayLoadGameControllerDBFromFile(const char *filepath)
{
    char *buffer = nullptr;
    u64 length = 0;
    FILE *f = fopen(filepath, "rb");
    if (f == nullptr)
    {
        lfLogError("unable to open file");
        return RC_NOT_FOUND;
    }

    fseek(f, 0, SEEK_END);
    length = ftell(f) + 1;
    fseek(f, 0, SEEK_SET);

    buffer = tmemcalloc(1, length);
    if (buffer == nullptr)
    {
        return RC_MEM_ALLOC_ERROR;
    }

    u64 fileSize = length - 1;
    bool readFailed = fread(buffer, 1, fileSize, f) != fileSize;
    fclose(f);
    if (readFailed)
    {
        lfLogError("unable to read file");
        tmemfree(buffer);
        return RC_ERROR;
    }

    int rc = SetGamepadMappings(buffer);
    tmemfree(buffer);

    return rc == 0 ? RC_OK : RC_ERROR;
}
