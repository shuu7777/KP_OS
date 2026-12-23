#ifndef CONFIG_H
#define CONFIG_H

#include "ini.h"

#define MAX_NAME 64

typedef struct {
    int  id;
    int *depends_on;  
    int  dep_count;            
    char semaphore[MAX_NAME]; 
    double duration;
    int  fail;
} Job;

typedef struct {
    char name[MAX_NAME];
    int  degree;
} SemaphoreDef;

typedef struct {
    int max_parallel;
    int job_count;
    Job *jobs; 

    int sem_count;
    SemaphoreDef *semaphores;
} Config;

int config_load(const char *path, Config *cfg);


void config_free(Config *cfg);


int config_find_job(const Config *cfg, int id);


int config_find_sem(const Config *cfg, const char *name);

#endif