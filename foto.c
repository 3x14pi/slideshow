#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "foto.h"
/* Dimensione massima di un tag (più margine di sicurezza) */
#define MAX_TAG_LUN 50   /*Massima lunghezza tag*/

static int cmp_cstr_ptr(const void *a, const void *b)
{
    const char *const *sa = (const char *const *)a;
    const char *const *sb = (const char *const *)b;
    return strcmp(*sa, *sb);
}

/*
 * IMPLEMENTAZIONE DELLA LETTURA
 * Legge i tag dallo stream di input e li memorizza nella struttura.
 */
void read_foto(Foto *p)
{
    int i, write;
    char buffer[MAX_TAG_LUN + 1];   /* Buffer temporaneo per la lettura */

    /* 1. Allocazione dell'array di puntatori  */
    p->tags = malloc(p->n_tags * sizeof(char *));
    if (p->tags == NULL) exit(EXIT_FAILURE);

    /* 2. Lettura e salvataggio dei singoli tag */
    for (i = 0; i < p->n_tags; i++) {
        
        /* Leggo la stringa nel buffer temporaneo limitando la lunghezza */
        scanf("%50s", buffer);
        /* Allocazione su misura: chiedo al sistema solo il necessario */
        p->tags[i] = malloc(strlen(buffer) + 1);
        if (p->tags[i] == NULL) exit(EXIT_FAILURE);
        /* Copio la stringa dal buffer temporaneo alla memoria definitiva */
        strcpy(p->tags[i], buffer);
    }

    /* Ordina i tag della foto e rimuove eventuali duplicati in O(t log t). */
    if (p->n_tags > 1) {
        qsort(p->tags, (size_t)p->n_tags, sizeof(char *), cmp_cstr_ptr);
        write = 1;
        for (i = 1; i < p->n_tags; i++) {
            if (strcmp(p->tags[i], p->tags[write - 1]) != 0) {
                p->tags[write++] = p->tags[i];
            } else {
                free(p->tags[i]);
            }
        }
        p->n_tags = write;
    }
}

/*
 * Libera la memoria
 */
void free_foto(Foto *p)
{
    int i;
    if (!p || !p->tags) return;
    /* Libero ogni singola stringa allocata */
    for (i = 0; i < p->n_tags; i++)
        free(p->tags[i]);
    /* Libero l'array che conteneva i puntatori */
    free(p->tags);
}
