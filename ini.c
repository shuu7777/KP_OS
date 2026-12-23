#include "ini.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>

static char *trim(char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    char *end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) end--;
    *end = '\0';
    return s;
}

int ini_load(const char *path, IniTable *table) {
    FILE *f = fopen(path, "r");
    if (!f) return 0;

    table->count = 0;
    char line[INI_MAX_VALUE + INI_MAX_KEY + 4];
    char current_section[INI_MAX_SECTION] = "";

    while (fgets(line, sizeof(line), f)) {
        char *s = trim(line);

        if (*s == '\0' || *s == ';' || *s == '#') continue;

        if (*s == '[') {
            char *end = strchr(s, ']');
            if (!end) continue;
            *end = '\0';
            strncpy(current_section, s + 1, INI_MAX_SECTION - 1);
            current_section[INI_MAX_SECTION - 1] = '\0';
            continue;
        }

        char *eq = strchr(s, '=');
        if (!eq) continue;

        *eq = '\0';
        char *key = trim(s);
        char *value = trim(eq + 1);

        if (table->count >= INI_MAX_ENTRIES) break;

        IniEntry *e = &table->entries[table->count++];
        strncpy(e->section, current_section, INI_MAX_SECTION - 1);
        e->section[INI_MAX_SECTION - 1] = '\0';
        strncpy(e->key, key, INI_MAX_KEY - 1);
        e->key[INI_MAX_KEY - 1] = '\0';
        strncpy(e->value, value, INI_MAX_VALUE - 1);
        e->value[INI_MAX_VALUE - 1] = '\0';
    }

    fclose(f);
    return 1;
}

const char *ini_get(const IniTable *table, const char *section, const char *key) {
    for (int i = 0; i < table->count; i++) {
        if (strcmp(table->entries[i].section, section) == 0 &&
            strcmp(table->entries[i].key, key) == 0)
            return table->entries[i].value;
    }
    return NULL;
}