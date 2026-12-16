#ifndef MINIMAKE_H
#define MINIMAKE_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/stat.h>

enum type{
    RULE,
    EXEC,
    DEP,
    VAR,
    EMPTY
};

struct node {
    enum type type;
    char* content;
    int num_children;
    struct node** children;
};

struct nodeQueue{
    struct node** queue;
    int num;
};


#endif