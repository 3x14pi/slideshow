#ifndef FOTO_H
#define FOTO_H

/*               STRUTTURA FOTO
 * Rappresenta un'immagine acquisita dall'input
 * Utilizza un array dinamico di stringhe per ottimizzare la memoria
 */

typedef struct {
    int id;         /* Indice progressivo della foto (0, 1, 2...) */
    char orient;    /* Orientamento: 'O' (Orizzontale) o 'V' (Verticale) */
    int n_tags;     /* Numero di tag associati */
    char **tags;    /* Array dinamico dei tags */
} Foto;

/*
 * Legge i tag di una foto dallo standard input
 * Allocazione dinamica: Alloca l'array di puntatori tags
 * Allocazione stringhe: Per ogni tag, alloca esattamente la memoria necessaria
 * (strlen + 1), evitando sprechi
 */
void read_foto(Foto *p);

/*
 * Libera tutta la memoria associata a una struttura Foto
 */
void free_foto(Foto *p);

#endif
