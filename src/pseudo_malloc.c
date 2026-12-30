#include "pseudo_malloc.h"
#include "buddy_allocator.h"
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <unistd.h>
#include <stdlib.h>
#include "sys/mman.h"

static BuddyAllocator alloc;
static char* memory_pool = NULL;

void pseudomalloc_init(void) {
    if (memory_pool != NULL) {
        return;
    }

    int total_nodes = (1 << (NUM_LEVELS+1)) - 1;
    size_t bitmap_bytes = BitMap_getBytes(total_nodes + 1);
    memory_pool = (char*)mmap(NULL,TOTAL_SIZE + bitmap_bytes ,PROT_READ | PROT_WRITE,MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    
    if (memory_pool== MAP_FAILED){
        printf("Errore mmap pool di memoria \n\n");
        memory_pool = NULL;
        return;
    }
    BuddyAllocator_init(&alloc, NUM_LEVELS, TOTAL_SIZE, memory_pool);
}

void* pseudomalloc(size_t size) {
    if(size<=0){
        printf("Dimensione non valida\n");
        return NULL;
    }
    //richiesta piccola
    if(size < (PAGE_SIZE/4)){
        return BuddyAllocator_malloc(&alloc,size);
    }

    //richesta grande --> direttamente con mmap

    if(size > SIZE_MAX - HEADER_SIZE) return NULL;
    size_t total_size = size + HEADER_SIZE;
    char* ptr = (char*)mmap(NULL, total_size ,PROT_READ | PROT_WRITE,MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    if (ptr == MAP_FAILED) {
        printf("Allocazione con mmap fallita\n");
        return NULL;
    }

    *((size_t*)ptr) = total_size;
    return (void*)(ptr + HEADER_SIZE);
}
void pseudofree(void* ptr){
    if(ptr==NULL){
        return;
    }

    //controlla se l'area di memoria puntata è gestita da un buddy
    if((char*)ptr>=memory_pool && (char*)ptr<(memory_pool+TOTAL_SIZE)){
        BuddyAllocator_free(&alloc, ptr);
    }else{//zona grande gestita con mmap
        char* real_ptr = (char*)ptr - HEADER_SIZE;
        size_t total_size = *(size_t*)real_ptr;
        munmap(real_ptr, total_size);
    }
}