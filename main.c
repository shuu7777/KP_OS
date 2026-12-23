#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include "graph.h"
#include "scheduler.h"

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s config.ini\n", argv[0]);
        return 1;
    }

    Config cfg;
    if (!config_load(argv[1], &cfg)) {
        fprintf(stderr, "ERROR: cannot load config '%s'\n", argv[1]);
        return 1;
    }

    if (!validate(&cfg)) {
        config_free(&cfg);
        return 2;
    }

    int failed = scheduler_run(&cfg);
    config_free(&cfg);

    if (failed) {
        fprintf(stderr, "DAG aborted due to job error\n");
        return 3;
    }

    printf("DAG completed successfully\n");
    return 0;
}