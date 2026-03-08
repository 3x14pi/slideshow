/*  DIRETTIVE */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "foto.h"
#include "slide.h"
#include "interesse.h"

#define ROW_LENGTH 256

                /* --- STRUTTURE DI SUPPORTO --- */

/* Struttura per conteggiare la frequenza dei tag */
typedef struct {
    char *tag;         /*Stringa del tag*/
    int freq;          /*Numero per la frequenza dei tags*/
} TagFreq;

/* Contenitore per i dati di input grezzi */
typedef struct {
    Foto *foto;         /*Array dinamico delle foto caricate*/
    int n_foto;         /*Numero totale di foto nel dataset*/
} Input;

/* Contenitore per i risultati dell'analisi statistica preliminare */
typedef struct {
    int n_orizz;        /* Numero slide orizzontali*/
    int n_vert;         /* Numero slide verticali*/
    int max_tags;       /* Numero massimo di tags*/
    int *tag_dist;      /* Array di distribuzione numero tag */
    TagFreq *tf;        /* Array per statistiche sui singoli tag */
    int n_tags;         /* Numero di tag distinti trovati */
} Analisi;

/* Struttura che rappresenta la soluzione finale */
typedef struct {
    Slide *slides;  /*Array dinamico di tutte le slide create*/
    int n_slides;   /*Numero totale di slide */
    int *order;     /* Array di indici: order[0] è l'indice della prima slide, ecc. */
    int *edge_w;    /* Punteggio delle transizioni lineari order[i] -> order[i+1] */
    int *edge_c;    /* Tag in comune per tie-break */
    int *edge_a;    /* Tag solo a sinistra per tie-break */
    int *edge_b;    /* Tag solo a destra per tie-break */
    int total_score;/* Somma dei punteggi lineari */
} Slideshow;

                /* --- PROTOTIPI --- */

/* Lettura input */
void InterpretaLineaComando(int argc, char *argv[], char *filedati);
void leggi_input(Input *in);

/* Parte 1: Analisi Statistica */
void analizza_foto(const Input *in, Analisi *a);
void analizza_tag(const Input *in, Analisi *a);

/* Parte 2: Slideshow */
void costruisci_slides(const Input *in, Slideshow *s);
void ordina_slideshow(Slideshow *s);
void riottimizza_ciclo(Slideshow *s);

/* Utilità e Output */
int punteggio_totale(const Slideshow *s);
void stampa_analisi(const Analisi *a);
void stampa_slideshow(const Slideshow *s);

/* Ordinamento */
int cmp_tag_alfa(const void *a, const void *b);
int cmp_tag_freq(const void *a, const void *b);
int cmp_cstr_ptr(const void *a, const void *b);

/* Utilità matching */
int count_common_sorted(char **a, int na, char **b, int nb);

/* Libera memoria */
void free_input(Input *in);
void free_analisi(Analisi *a);
void free_slideshow(Slideshow *s);

                        /* --- MAIN --- */

int main(int argc, char *argv[])
{

/* Parte dichiarativa */
    char filedati[ROW_LENGTH];  
    Input in;
    Analisi a;
    Slideshow s;

/* 1. CONFIGURAZIONE E LETTURA INPUT */
    InterpretaLineaComando(argc, argv, filedati);
    if (freopen(filedati, "r", stdin) == NULL) {
        fprintf(stderr, "Errore apertura file %s\n", filedati);
        exit(EXIT_FAILURE);
    }

/*  Legge input dal file e costruisce la struttura */
    leggi_input(&in);

/*  2. FASE DI ANALISI PRELIMINARE */
    /* Calcola statistiche su orientamento, frequenza tag e stampa */
    analizza_foto(&in, &a);
    analizza_tag(&in, &a);
    stampa_analisi(&a);

/*  3. RISOLUZIONE DEL PROBLEMA SLIDESHOW */
    /* Passo A: Creazione slide  */
    costruisci_slides(&in, &s);
    
    /* Passo B: Ordinamento sequenziale (Algoritmo Greedy) */
    ordina_slideshow(&s);
    
    /* Passo C: Riottimizzazione (Taglio del ciclo) */
    riottimizza_ciclo(&s);
/*  4. Output */
    stampa_slideshow(&s);

/*  5. Libera memoria  */
    free_slideshow(&s);
    free_analisi(&a);
    free_input(&in);

    return EXIT_SUCCESS;
}

/* --- IMPLEMENTAZIONE FUNZIONI --- */

void InterpretaLineaComando(int argc, char *argv[], char *filedati)
{
    if (argc != 2) {
        fprintf(stderr, "Errore nella linea di comando!\n");
        exit(EXIT_FAILURE);
    }
    strncpy(filedati, argv[1], ROW_LENGTH - 1);
    filedati[ROW_LENGTH - 1] = '\0';
}

/* LETTURA INPUT
 * Legge dal file i dati globali e i dettagli di ogni singola foto
 */
void leggi_input(Input *in)
{
    int i;
    /* 1. Lettura numero totale di foto */
    if (scanf("%d", &in->n_foto) != 1 || in->n_foto < 0) {
        fprintf(stderr, "Formato input non valido (numero foto)\n");
        exit(EXIT_FAILURE);
    }
    /* 2. Allocazione array strutture Foto */
    in->foto = malloc(in->n_foto * sizeof(Foto));
    if (!in->foto) exit(EXIT_FAILURE);
    /* 3. Lettura dettagli singole foto */
    for (i = 0; i < in->n_foto; i++) {
        in->foto[i].id = i;     
        if (scanf(" %c", &in->foto[i].orient) != 1) {
            fprintf(stderr, "Formato input non valido (orientamento foto %d)\n", i);
            exit(EXIT_FAILURE);
        }
        if (scanf("%d", &in->foto[i].n_tags) != 1 || in->foto[i].n_tags < 0) {
            fprintf(stderr, "Formato input non valido (numero tag foto %d)\n", i);
            exit(EXIT_FAILURE);
        }
        read_foto(&in->foto[i]);
    }
}
            /* --- SEZIONE ANALISI --- */
            
/*  Risolve il problema di determinare il numero di foto
    orizzontali e verticali, il massimo numero di tag
    e crea un istogramma dei tag         */
void analizza_foto(const Input *in, Analisi *a)
{
    int i;
    a->n_orizz = a->n_vert = a->max_tags = 0;
/*Analizzo il numero di foto orizzontali e verticali*/
    for (i = 0; i < in->n_foto; i++) {
        if (in->foto[i].orient == 'O')
            a->n_orizz++;
        else
            a->n_vert++;
/*Tengo traccia del massimo numero di tag per dimensionare l'istogramma*/
        if (in->foto[i].n_tags > a->max_tags)
            a->max_tags = in->foto[i].n_tags;
    }
/* Allocazione istogramma (calloc inizializza a 0) */
    a->tag_dist = calloc(a->max_tags + 1, sizeof(int));
    if (!a->tag_dist) exit(EXIT_FAILURE);

    for (i = 0; i < in->n_foto; i++)
        a->tag_dist[in->foto[i].n_tags]++;
}

            /* ANALISI TAG  */

/* Risolve il problema che individua i tag distinti
   presenti in input e calcola la loro frequenza */
void analizza_tag(const Input *in, Analisi *a)
{
    int i, j, k, total_tags;
    char **all_tags;

    total_tags = 0;
    for (i = 0; i < in->n_foto; i++)
        total_tags += in->foto[i].n_tags;

    if (total_tags == 0) {
        a->tf = NULL;
        a->n_tags = 0;
        return;
    }

    all_tags = malloc((size_t)total_tags * sizeof(char *));
    if (!all_tags) exit(EXIT_FAILURE);

    k = 0;
    for (i = 0; i < in->n_foto; i++) {
        for (j = 0; j < in->foto[i].n_tags; j++)
            all_tags[k++] = in->foto[i].tags[j];
    }

    qsort(all_tags, (size_t)total_tags, sizeof(char *), cmp_cstr_ptr);

    a->n_tags = 1;
    for (i = 1; i < total_tags; i++) {
        if (strcmp(all_tags[i - 1], all_tags[i]) != 0)
            a->n_tags++;
    }

    a->tf = malloc((size_t)a->n_tags * sizeof(TagFreq));
    if (!a->tf) exit(EXIT_FAILURE);

    k = 0;
    i = 0;
    while (i < total_tags) {
        int start = i;
        char *p;
        while (i < total_tags && strcmp(all_tags[start], all_tags[i]) == 0)
            i++;
        p = malloc(strlen(all_tags[start]) + 1);
        if (!p) exit(EXIT_FAILURE);
        strcpy(p, all_tags[start]);
        a->tf[k].tag = p;
        a->tf[k].freq = i - start;
        k++;
    }

    free(all_tags);
}

            /* --- SEZIONE ORDINAMENTO  --- */
int cmp_cstr_ptr(const void *a, const void *b)
{
    const char *const *sa = (const char *const *)a;
    const char *const *sb = (const char *const *)b;
    return strcmp(*sa, *sb);
}
/*Confronto alfabetico*/
int cmp_tag_alfa(const void *a, const void *b)
{
    const TagFreq *x = (const TagFreq *)a;
    const TagFreq *y = (const TagFreq *)b;
    return strcmp(x->tag, y->tag);
}
/*Confronto per frequenza (Decrescente)*/
int cmp_tag_freq(const void *a, const void *b)
{
    const TagFreq *x = (const TagFreq *)a;
    const TagFreq *y = (const TagFreq *)b;
    if (x->freq != y->freq)
        return y->freq - x->freq;
    return strcmp(x->tag, y->tag);
}

int count_common_sorted(char **a, int na, char **b, int nb)
{
    int i = 0, j = 0, common = 0;
    while (i < na && j < nb) {
        int cmp = strcmp(a[i], b[j]);
        if (cmp == 0) {
            common++;
            i++;
            j++;
        } else if (cmp < 0) {
            i++;
        } else {
            j++;
        }
    }
    return common;
}

/*Risolve il problema della stampa preliminare nel formato richiesto */
void stampa_analisi(const Analisi *a)
{
    int i;
    /*Stampa il numero di foto orizzontali e vericali nella galleria */
    printf("%d foto orizzontali\n", a->n_orizz);
    printf("%d foto verticali\n", a->n_vert);
    /*Stampa distribuzione per numero di tag decrescenti*/
    for (i = a->max_tags; i >= 0; i--)
        if (a->tag_dist[i] > 0)
            printf("%d tag %d foto\n", i, a->tag_dist[i]);
    /*Stampa il numero dei tag distinti e l'elecendo dei tag ordinati alfabeticamente */
    qsort(a->tf, (size_t)a->n_tags, sizeof(TagFreq), cmp_tag_alfa);
    printf("%d\n", a->n_tags);
    for (i = 0; i < a->n_tags; i++)
        printf("%s\n", a->tf[i].tag);
    /*Stampa il numero dei tag distinti e l'elenco dei tag ordinati alfabeticamente */
    qsort(a->tf, (size_t)a->n_tags, sizeof(TagFreq), cmp_tag_freq);
    printf("%d\n", a->n_tags);
    for (i = 0; i < a->n_tags; i++)
        printf("%s %d\n", a->tf[i].tag, a->tf[i].freq);
}

                        /* --- SLIDESHOW --- */

/* FASE 1: CREAZIONE SLIDES
 * Risolve il problema di costruire l'insieme delle slide dello slideshow partendo dalle foto in input
 * Converte l'input (Foto) in oggetti di lavoro (Slide).
 * - Le foto Orizzontali (O) diventano slide singole immediatamente.
 * - Le foto Verticali (V) vengono accoppiate usando una strategia Greedy.
 */ 
void costruisci_slides(const Input *in, Slideshow *s)
{
    int i, j;
    int best_i, best_j;              /* Indici delle due foto che formano la coppia ottima */                            
    int best_tot;                    /* Numero massimo di tag totali trovato */
    int best_comune;                 /* Numero di tag comuni della coppia ottima  */
    int first;                       /* Flag booleano. vale 1 solo alla prima coppia valida trovata */
    int comune;                      /* Conta quanti tag sono uguali*/
    int tot;                         /* Conta la somma sei tag delle due foto*/
    int *used = calloc(in->n_foto, sizeof(int));/*used[i]==0 La foto i non è ancora stata usata */
    if (!used) exit(EXIT_FAILURE);              /*used[i]==1 La foto i è già stata usata */
    
    /* Allocazione memoria dell'array di slide */
    s->slides = malloc(in->n_foto * sizeof(Slide));
    if (!s->slides) exit(EXIT_FAILURE);
    /* Inizializzo il numero di slide a 0 */
    s->n_slides = 0;

    /* PASSO A: Gestione Foto Orizzontali (O)
       Vengono inserite direttamente senza necessità di accoppiamento */
    for (i = 0; i < in->n_foto; i++) {
        if (in->foto[i].orient == 'O') {
            s->slides[s->n_slides++] =     /* Inserisci la slide creata nell'array slides e incrementa il numero totale di slide */
                make_slide_singola(in->foto[i].id,      
                                   in->foto[i].n_tags,
                                   in->foto[i].tags);
        used[i]=1; /*La foto i è segnata come inserita*/
        }
    }

    /* PASSO B: Accoppiamento Foto Verticali (V) - Algoritmo Greedy  */
    while (1) {          
        best_i = -1, best_j = -1;       
        best_tot = 0;                   
        best_comune = 0;                
        first = 1;                      /*Flag per prima iterazione valida */

        /* 1. Cerco la prima foto verticale 'i' non ancora usata */
        for (i = 0; i < in->n_foto; i++) {
            if (in->foto[i].orient != 'V' || used[i]) continue; 

            /* 2. Cerco miglior foto 'j' tra tutte le successive */
            for (j = i + 1; j < in->n_foto; j++) {  
               if (in->foto[j].orient != 'V' || used[j]) continue;
                comune = count_common_sorted(in->foto[i].tags, in->foto[i].n_tags,
                                             in->foto[j].tags, in->foto[j].n_tags);
                /*Calcolo unione*/
                tot = in->foto[i].n_tags + in->foto[j].n_tags-comune;

                /*CRITERIO DI SCELTA*/                             /*LOGICA:                                */
                if (first ||                                       /*Prima coppia valida trovata*/
                    tot > best_tot ||                              /*Massimizzare il numero di totale di tag */ 
                   (tot == best_tot && comune < best_comune)) {    /*A parità di totale, minimizzare l'intersezione (comune)*/

                    best_tot = tot;
                    best_comune = comune;
                    best_i = i;
                    best_j = j;
                    first = 0;
                }
            }
        }

        /*Fine ricerca: non restano foto verticali utilizzabili. esco dal ciclo while */
        if (best_i == -1) break;
        /* Creo la slide unendo le due foto migliori trovate */
        s->slides[s->n_slides++] =
            make_slide_coppia(in->foto[best_i].id,
                              in->foto[best_j].id,
                              in->foto[best_i].n_tags,
                              in->foto[best_i].tags,
                              in->foto[best_j].n_tags,
                              in->foto[best_j].tags);
        /* Marco entrambe le foto come usate per non riutilizzarle */
        used[best_i] = used[best_j] = 1;
    }
    /*Pulizia finale*/
    free(used);
}

/*
 * FASE 2: ORDINAMENTO (GREEDY)
 * Costruisce la sequenza di slide cercando, passo dopo passo, la slide successiva
 * che massimizza il punteggio di transizione.
 */
void ordina_slideshow(Slideshow *s)
{
    int i, j;
    int w, c, a, b;                              /* Variabili per i punteggi parziali */
    /* Array di supporto per non riutilizzare slide già inserite nella sequenza */
    int *used = calloc(s->n_slides, sizeof(int));/* used[i]==0 La slide i non è ancora stata usata*/
    if (!used) exit(EXIT_FAILURE);               /* used[i]==1 La slide i è già stata usata */

    s->order = malloc(s->n_slides * sizeof(int));/* order[k]=inidce della slide va in posizione k nello slishow finale*/
    if (!s->order) exit(EXIT_FAILURE);           
    s->edge_w = calloc((size_t)(s->n_slides > 1 ? s->n_slides - 1 : 0), sizeof(int));
    s->edge_c = calloc((size_t)(s->n_slides > 1 ? s->n_slides - 1 : 0), sizeof(int));
    s->edge_a = calloc((size_t)(s->n_slides > 1 ? s->n_slides - 1 : 0), sizeof(int));
    s->edge_b = calloc((size_t)(s->n_slides > 1 ? s->n_slides - 1 : 0), sizeof(int));
    if ((s->n_slides > 1) && (!s->edge_w || !s->edge_c || !s->edge_a || !s->edge_b))
        exit(EXIT_FAILURE);
    s->total_score = 0;

    s->order[0] = 0;    /* Inizializzo come prima slide la slide 0(Orizzontale, per via di costruisci_slide*/
    used[0] = 1;        /* Marchio la prima slide come usata */
    /* CICLO PRINCIPALE: Riempie le posizioni dalla 1 alla N-1 */
    for (i = 1; i < s->n_slides; i++) {
        int best = -1;                  /*Indice della migliore slide candidata*/
        int best_w = -1;                /*Miglior valore di interesse trovato*/
        int tc = -1, ta = -1, tb = -1;  /*Tag comuni/Tag solo slide precedente / Tag solo slide successive*/
            /*Scorro tra le slide */
        for (j = 0; j < s->n_slides; j++) {
            if (used[j]) continue;  /*Salto le slide già inserite*/
            /*Calcolo interesse: confronto la slide precedente con quella candidata*/
            w = slide_interesse(&s->slides[s->order[i - 1]],
                               &s->slides[j],
                               &c, &a, &b);
            /*CRITERIO DI SCELTA*/
            if (best == -1 ||                                   /*Se è la prima candidata, accettala */
                w > best_w ||                                   /*Interesse maggiore*/
               (w == best_w && c > tc) ||                       /*A parità, più tag comuni */
               (w == best_w && c == tc && a > ta) ||            /*A parità, più tag solo nella precedente */
               (w == best_w && c == tc && a == ta && b > tb)) { /*A parità, più tag nella candidata  */
                best = j;
                best_w = w;
                tc = c;
                ta = a;
                tb = b;
            }
        }
        /* Confermo la scelta migliore e la marco come usata */
        s->order[i] = best;
        used[best] = 1;
        s->edge_w[i - 1] = best_w;
        s->edge_c[i - 1] = tc;
        s->edge_a[i - 1] = ta;
        s->edge_b[i - 1] = tb;
        s->total_score += best_w;
    }
    /*Libera memoria*/
    free(used);
}

/*
 * FASE 3: OTTIMIZZAZIONE CICLICA 
 * L'approccio Greedy lineare soffre della scelta arbitraria della slide iniziale.
 * Questa funzione chiude la sequenza in un anello virtuale e la "taglia" nel punto
 * in cui la transizione ha il peso minore.
 */
void riottimizza_ciclo(Slideshow *s)
{
    int i, k;
    int min_i;      /* Indice della slide da cui parte la transizione peggiore (n-1 => chiusura) */
    
    /* Variabili per tracciare la transizione peggiore trovata */
    int min_w;      /* Minimo interesse */
    int min_c;      /* Minima intersezione  */
    int min_a;      /* Minima diff. diretta */
    int min_b;      /* Minima diff. inversa  */

    int c, a, b;    /* Variabili temporanee per la transizione di chiusura */
    int w;          /* Interesse di chiusura */
    int *tmp;       /* Array di appoggio per la rotazione */

    /* Controllo di sicurezza */
    if (s->n_slides < 2)
        return;

    /* Inizializzo il minimo con la prima transizione già nota (0 -> 1) */
    min_w = s->edge_w[0];
    min_c = s->edge_c[0];
    min_a = s->edge_a[0];
    min_b = s->edge_b[0];
    min_i = 0;

    /* 2. SCANSIONE DELLE TRANSIZIONI LINEARI GIA' NOTE */
    for (i = 1; i < s->n_slides - 1; i++) {
        if (s->edge_w[i] < min_w ||
           (s->edge_w[i] == min_w && s->edge_c[i] < min_c) ||
           (s->edge_w[i] == min_w && s->edge_c[i] == min_c && s->edge_a[i] < min_a) ||
           (s->edge_w[i] == min_w && s->edge_c[i] == min_c && s->edge_a[i] == min_a && s->edge_b[i] < min_b)) {
            min_w = s->edge_w[i];
            min_c = s->edge_c[i];
            min_a = s->edge_a[i];
            min_b = s->edge_b[i];
            min_i = i;
        }
    }

    /* 3. VALUTO SOLO LA TRANSIZIONE DI CHIUSURA (ultimo -> primo), non nota nel greedy lineare */
    w = slide_interesse(&s->slides[s->order[s->n_slides - 1]],
                        &s->slides[s->order[0]],
                        &c, &a, &b);
    if (w < min_w ||
       (w == min_w && c < min_c) ||
       (w == min_w && c == min_c && a < min_a) ||
       (w == min_w && c == min_c && a == min_a && b < min_b)) {
        min_w = w;
        min_c = c;
        min_a = a;
        min_b = b;
        min_i = s->n_slides - 1; /* taglio sulla chiusura: nessuna rotazione */
    }

    /* Aggiorno il punteggio totale lineare senza ricalcolo completo */
    s->total_score = s->total_score + w - min_w;

    /* 4. ROTAZIONE DELL'ARRAY */
    if (min_i < s->n_slides - 1) {
        tmp = malloc(s->n_slides * sizeof(int));
        if (!tmp) exit(EXIT_FAILURE);

        k = 0;
        for (i = min_i + 1; i < s->n_slides; i++)
            tmp[k++] = s->order[i];
        for (i = 0; i <= min_i; i++)
            tmp[k++] = s->order[i];
        for (i = 0; i < s->n_slides; i++)
            s->order[i] = tmp[i];

        free(tmp);
    }
}

/* Interesse totale */
int punteggio_totale(const Slideshow *s)
{
    return s->total_score;
}

/*
 * STAMPA SLIDESHOW
 * Stampa il risultato rispettando il formato richiesto:
 * 1. Punteggio Totale
 * 2. Numero di Slide
 * 3. Elenco degli ID delle foto (uno per riga se O, due se V(In ordine crescente))
 */
void stampa_slideshow(const Slideshow *s)
{
    int i;

    printf("%d\n", punteggio_totale(s));
    printf("%d\n", s->n_slides);

    for (i = 0; i < s->n_slides; i++) {
        Slide *sl = &s->slides[s->order[i]];
        if (sl->foto2 == -1)
            printf("%d\n", sl->foto1);
        else
            printf("%d %d\n", sl->foto1, sl->foto2);
    }
}

/* --- LIBERA MOMORIA --- */
/* Le seguenti funzioni evitano Memory Leaks liberando le risorse in ordine inverso all'allocazione */

/*
 * Libera la memoria dell'Input
 */
void free_input(Input *in)
{
    int i;
    /* Libero il contenuto di ogni foto (tag) */
    for (i = 0; i < in->n_foto; i++)
        free_foto(&in->foto[i]);
    /* Libero l'array di strutture Foto */
    free(in->foto);
}

/*
 * Libera la memoria delle statistiche
 */
void free_analisi(Analisi *a)
{
    int i;
    /* Libero l'istogramma */
    free(a->tag_dist);
    /* Libero le stringhe allocate dinamicamente per i tag unici */
    for (i = 0; i < a->n_tags; i++)
        free(a->tf[i].tag);
    /* Libero l'array di strutture TagFreq */
    free(a->tf);
}

/*
 * Libera la memoria dello Slideshow finale
 */
void free_slideshow(Slideshow *s)
{
    int i;
    /* Libero ogni singola slide  */
    for (i = 0; i < s->n_slides; i++)
        free_slide(&s->slides[i]);
    /* 2. Libero l'array delle slide */
    free(s->slides);
    /* 3. Libero l'array degli indici di ordinamento */
    free(s->order);
    free(s->edge_w);
    free(s->edge_c);
    free(s->edge_a);
    free(s->edge_b);
}
