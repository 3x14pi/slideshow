#ifndef SLIDE_H
#define SLIDE_H

/*
 * STRUTTURA SLIDE
 * Rappresenta una schermata dello slideshow
 * Può contenere una foto orizzontale o due foto verticali
 * Mantiene una propria copia dei tag (indipendente dalle foto originali)
 */
typedef struct {
    int foto1;      /* ID della prima foto (sempre valido) */
    int foto2;      /* ID della seconda foto. Vale -1 se la slide è singola (O) */
    int n_tags;     /* Numero totale di tag unici nella slide */
    char **tags;    /* Array dinamico dei tag (Unione dei tag delle foto) */
} Slide;

/*
 * Crea una slide contenente una singola foto orizzontale
 * Effettua una copia profonda dei tag
 */
Slide make_slide_singola(int foto_id, int n_tags, char **tags);

/*
 * Crea una slide combinando due foto verticali
 * - Unisce i tag delle due foto eliminando i duplicati (Unione Insiemistica)
 * - Effettua una copia profonda dei tag 
 */
Slide make_slide_coppia(int p1, int p2,
                      int n1, char **t1,
                      int n2, char **t2);

/*
 * Libera la memoria allocata per una slide (array tags e stringhe)
 */
void free_slide(Slide *s);

#endif
