#ifndef INTERESSE_H
#define INTERESSE_H

#include "slide.h"
/*
 * Calcola l'indice di interesse della transizione dalla slide 'a' alla slide 'b'
 *
 * Restituisce il valore minimo tra:
 * - Numero di tag in comune (intersezione)
 * - Numero di tag presenti solo in 'a' (differenza A-B)
 * - Numero di tag presenti solo in 'b' (differenza B-A)
 *
 * I puntatori 'comune', 'solo_a', 'solo_b' vengono aggiornati con i
 * rispettivi valori calcolati
 */
int slide_interesse(const Slide *a, const Slide *b,
                   int *comune,
                   int *solo_a,
                   int *solo_b);

#endif
