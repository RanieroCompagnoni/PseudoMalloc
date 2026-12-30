#include <stdio.h>
#include <string.h>
#include "pseudo_malloc.h"

#define NUM_BLOCCHI 1024
#define SLOT 400

//alloca e libera blocchi di dimensione casuale in ordine casuale 
int test_dimensioni_diverse(){
    unsigned char *p[SLOT] = {0};
    size_t len[SLOT];

    srand(1);

    for(int i=0; i<200000; i++){
        int k = rand()%SLOT;
        if(p[k]==NULL){
            len[k] = 1 + rand() % 1023;
            p[k] = pseudomalloc(len[k]);
            if(p[k]==NULL) return 0;
            memset(p[k], k%256, len[k]);
        }else{
            //controllo che non si siano sovrascritti
            for(size_t j=0; j<len[k];j++){
                if(p[k][j] != k%256){
                    printf("ERRORE: blocco %d corrotto al byte %zu (operazione %d)\n",k,j,i);
                    return 0;
                }
            }
            pseudofree(p[k]);
            p[k]=NULL;
        }
    }
    for (int k=0; k< SLOT; k++) pseudofree(p[k]);
    return 1;
}

int main(void) {
    printf("============== TESTER PSEUDOMALLOC ==============\n\n");

    printf("==============Inizializzazione pseudomalloc==============\n");
    pseudomalloc_init();

    printf("\n==============Test dimensioni diverse==============\n");
    if(!test_dimensioni_diverse()) return 1;
    printf("Nessun blocco corrotto\n");

    printf("\n==============Test caso limite allocazione (PAGE_SIZE/4) bytes==============\n");

    //test 1023 byte -> BuddyAllocator
    char * p1 = (char*)pseudomalloc(1023);
    if(p1==NULL){
        printf("Errore di Allocazione per 1023 byte; buddy = %p\n",(void*)p1);
        return 1;
    }
    memset(p1,1, 1023);
    printf("-> 1023 byte allocati con buddy all'indirizzo %p | primo byte : %u | ultimo byte : %u\n\n",(void*)p1, (unsigned char)p1[0], (unsigned char)p1[1022]);

    char * p2 = (char*)pseudomalloc(1024);
    //test 1024 byte -> mmap
    if(p2==NULL){
        printf("Errore di Allocazione per 1024 byte; mmap = %p\n",(void*)p2);
        return 1;
    }
    memset(p2,2, 1024);
    printf("-> 1024 byte allocati con mmap all'indirizzo %p | primo byte : %u | ultimo byte : %u\n\n",(void*)p2, (unsigned char)p2[0], (unsigned char)p2[1023]);

    pseudofree(p1);
    pseudofree(p2);
    printf("Allocazioni 1023 e 1024 byte eseguite correttamente\n\n");

    //test allocazione albero completo con buddy (1MB e 15 livelli )
    //blocchi da 500 bytes + HEADER = 516 BYTEs in un 1MB ce ne stanno 1024
    printf("==============Test allocazione di tutti i nodi dell'albero==============\n");
    int total_nodes = (1 << (NUM_LEVELS+1)) - 1;
    char** nodi = malloc((size_t)total_nodes * sizeof(char*));
    for(int i=0; i<NUM_BLOCCHI; i++){
        nodi[i] = (char*)pseudomalloc(500);
        if(nodi[i]==NULL){
            printf("Allocazione sblocco fallita all'indice: %d\n\n",i);
            return 1;
        }
        memset(nodi[i],i,500);
        //stampa di byte significativi di alcuni nodi per verifica 
        if(i==0 || i==1 || i==NUM_BLOCCHI/2 || i==NUM_BLOCCHI-1) {
            for(int j=0; j<500; j++){
                if(j==0 || j==1 || j==250 || j==499){
                    printf("Blocco[%d] -> addr: %p | byte[%d]: %u\n",i,(void*)nodi[i],j,(unsigned char)nodi[i][j]);
                }
            }
        }
    }
    printf("==============Allocati %d blocchi correttamente==============\n",NUM_BLOCCHI);

    //ora l'albero è completamente pieno qualsiasi altro allocazione è impossibile
    void* overflow = pseudomalloc(100);
    if (overflow != NULL) {
        printf("Errore l'albero non era stato completamente allocato\n\n");
        return 1;
    }

    //test per vedere se ci sono stati errori di ripetizione nell'allocazione 
    for(int i=0; i<NUM_BLOCCHI; i++){
        unsigned char expected = (unsigned char) i;
        for(int j=0; j<500; j++){
            unsigned char actual = (unsigned char) nodi[i][j];
            if(actual != expected){
                printf("Errore , node %d byte %d = %u invece che %u\n",i,j, (unsigned int)actual, (unsigned int)expected);
                return 1;
            }
        }
    }

    //free tutti i nodi
    for(int i=0; i<NUM_BLOCCHI; i++){
        pseudofree(nodi[i]);
    }

    free(nodi);

    
    printf("\n=====Richiesta 100 byte (buddy_allocator)=====\n");
    p1 = (char*)pseudomalloc(100);
    if (p1) {
        strcpy(p1, "Allocato con buddy_allocator");
        printf(" -> Allocato a %p | Contenuto: %s\n", (void*)p1, p1);
    } else {
        printf(" -> Allocazione Fallita\n");
    }

    printf("\n=====Richiesta 5000 byte (mmap)=====\n");
    p2 = (char*)pseudomalloc(5000);
    if (p2) {
        strcpy(p2, "Allocato con mmap");
        printf(" -> Allocato a %p | Contenuto: %s\n", (void*)p2, p2);
    } else {
        printf(" -> Allocazione Fallita\n");
    }
    
    void * mixed[50];
    printf("==============Test Allocazione mista==============\n\n");
    for(int i=0; i < 50; i++){
        size_t sz;
        if(i%2==0){
            sz = 256;
        }else{
            sz = 4096;
        }

        mixed[i]=pseudomalloc(sz);
        if(mixed[i]==NULL){
            printf("Errore nell'allocazione mista , all'indice %d con size = %zu\n\n",i,sz);
            return 1;
        }
        memset(mixed[i],i,sz);

        unsigned char *ptr = (unsigned char *)mixed[i];

        if(i%2==0){
            printf("Blocco[%d] -> addr: %p | byte[0]: %u | byte[1] : %u | byte[128] : %u | byte[255] : %u\n",i, (void *)ptr, ptr[0], ptr[1], ptr[128], ptr[255]);
        }else{
            printf("Blocco[%d] -> addr: %p | byte[0]: %u | byte[1] : %u | byte[2048] : %u | byte[4096] : %u\n",i, (void *)ptr, ptr[0], ptr[1], ptr[2048], ptr[4095]);
        }
    }

    for(int i=0; i< 50; i++){
        pseudofree(mixed[i]);
    }

    printf("\n=====Deallocazione memorie=====\n");
    pseudofree(p1);
    printf(" -> p1 liberato.\n");

    pseudofree(p2);
    printf(" -> p2 liberato.\n");
    printf("\n=== TEST COMPLETATI ===\n");
    
    return 0;
}