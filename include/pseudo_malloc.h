#pragma once

#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include <stdlib.h>

#define PAGE_SIZE 4096
#define TOTAL_SIZE (1024*1024) //1MB
#define NUM_LEVELS 15       //le foglie avranno dimensione 32byte

void pseudomalloc_init(void);

void* pseudomalloc(size_t size);

void pseudofree(void* ptr);