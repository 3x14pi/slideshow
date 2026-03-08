#include <string.h>
#include "interesse.h"


int slide_interesse(const Slide *a, const Slide *b,
                   int *comune,
                   int *solo_a, 
                   int *solo_b) 
{
    int i = 0, j = 0;

    /* Inizializzazione contatori a zero */
    *comune = 0;
    *solo_a = 0;
    *solo_b = 0;

    /* Scan lineare dei due array ordinati e senza duplicati. */
    while (i < a->n_tags && j < b->n_tags) {
        int cmp = strcmp(a->tags[i], b->tags[j]);
        if (cmp == 0) {
            (*comune)++;
            i++;
            j++;
        } else if (cmp < 0) {
            (*solo_a)++;
            i++;
        } else {
            (*solo_b)++;
            j++;
        }
    }
    *solo_a += a->n_tags - i;
    *solo_b += b->n_tags - j;
    
    /* 3. Restituzione del minimo */
    if (*comune <= *solo_a && *comune <= *solo_b)
        return *comune;
    if (*solo_a <= *solo_b)
        return *solo_a;
    return *solo_b;
}
