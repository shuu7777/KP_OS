#ifndef INI_H
#define INI_H

#define INI_MAX_ENTRIES 512
#define INI_MAX_SECTION 64
#define INI_MAX_KEY     64
#define INI_MAX_VALUE   256

typedef struct {
    char section[INI_MAX_SECTION];
    char key[INI_MAX_KEY];
    char value[INI_MAX_VALUE];
} IniEntry;

typedef struct {
    IniEntry entries[INI_MAX_ENTRIES];
    int count;
} IniTable;


int ini_load(const char *path, IniTable *table);


const char *ini_get(const IniTable *table, const char *section, const char *key);

#endif