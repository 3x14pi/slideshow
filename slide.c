#include <stdlib.h>
#include <string.h>
#include "slide.h"

/*
 * Crea una copia profonda di un array di stringhe
 * Serve per duplicare i tag dalla struct Foto alla struct Slide
 */
static char **copia_tags(int n, char **ct) {
    int i;
    /* Allocazione array di puntatori */
    char **dst = malloc(n * sizeof(char *));
    if (dst == NULL) exit(EXIT_FAILURE);

    for (i = 0; i < n; i++) {
        /* Allocazione e copia della singola stringa */
        dst[i] = malloc(strlen(ct[i]) + 1);
        if (dst[i] == NULL) exit(EXIT_FAILURE);
        strcpy(dst[i], ct[i]);
    }
    return dst;
}
/*
 * COSTRUTTORE SLIDE SINGOLA (FOTO ORIZZONTALE)
 * copia i dati della foto originale.
 */
Slide make_slide_singola(int foto_id, int n_tags, char **tags) {
    Slide s;
    s.foto1 = foto_id;
    s.foto2 = -1;       /*-1 indica slide singola */
    s.n_tags = n_tags;
    s.tags = copia_tags(n_tags, tags); 
    return s;
}
/*
 * COSTRUTTORE SLIDE DOPPIA (COPPIA FOTO VERTICALI)
 * Implementa l'unione insiemistica dei tag: T_slide = T1 U T2
 */
Slide make_slide_coppia(int p1, int p2,
                      int n1, char **t1,
                      int n2, char **t2)
{
    int i = 0, j = 0;
    Slide s;
    s.foto1 = p1;
    s.foto2 = p2;

    /* 1. ALLOCAZIONE PREVENTIVA (CASO PEGGIORE)
       Nel caso peggiore (nessun tag in comune), la slide avrà n1 + n2 tag
       Alloco subito il massimo per evitare reallocazioni successive  */
    s.tags = malloc((n1 + n2) * sizeof(char *));
    if (s.tags == NULL) exit(EXIT_FAILURE);

    s.n_tags = 0;

    /* Merge lineare di due array ordinati e senza duplicati. */
    while (i < n1 && j < n2) {
        int cmp = strcmp(t1[i], t2[j]);
        const char *src;
        if (cmp == 0) {
            src = t1[i];
            i++;
            j++;
        } else if (cmp < 0) {
            src = t1[i++];
        } else {
            src = t2[j++];
        }
        s.tags[s.n_tags] = malloc(strlen(src) + 1);
        if (s.tags[s.n_tags] == NULL) exit(EXIT_FAILURE);
        strcpy(s.tags[s.n_tags], src);
        s.n_tags++;
    }
    while (i < n1) {
        s.tags[s.n_tags] = malloc(strlen(t1[i]) + 1);
        if (s.tags[s.n_tags] == NULL) exit(EXIT_FAILURE);
        strcpy(s.tags[s.n_tags], t1[i]);
        s.n_tags++;
        i++;
    }
    while (j < n2) {
        s.tags[s.n_tags] = malloc(strlen(t2[j]) + 1);
        if (s.tags[s.n_tags] == NULL) exit(EXIT_FAILURE);
        strcpy(s.tags[s.n_tags], t2[j]);
        s.n_tags++;
        j++;
    }

    return s;
}
/*
 * IMPLEMENTAZIONE DELLA DEALLOCAZIONE
 */
void free_slide(Slide *s) {
    int i;
    if (!s) return;
    /* Libero le stringhe */
    for (i = 0; i < s->n_tags; i++)
        free(s->tags[i]);
    /* Libero l'array */
    free(s->tags);
}
