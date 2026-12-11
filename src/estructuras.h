#ifndef ESTRUCTURAS_H
#define ESTRUCTURAS_H

// ESTRUCTURA DE LISTA ENLAZADA
typedef struct Nodo {
    int id;
    struct Nodo *siguiente;
} Nodo;

typedef struct NodoPila {
    int estado;
    struct NodoPila *siguiente;
} NodoPila;

typedef struct {
    NodoPila *cima;
} Pila;


// ESTRUCTURA DE COLA
typedef struct NodoCola {
    int evento;
    struct NodoCola *siguiente;
} NodoCola;

typedef struct {
    NodoCola *frente;
    NodoCola *final;
} Cola;

// ===== ÁRBOL DE DECISIONES DEL VILLANO =====

typedef enum {
    NODO_DECISION_DISTANCIA,
    ACCION_ATAQUE_RAPIDO,
    ACCION_ATAQUE_ALCANCE
} TipoNodoArbol;

typedef struct NodoArbol {
    TipoNodoArbol tipo;
    float distanciaLimite;

    struct NodoArbol *izquierda;
    struct NodoArbol *derecha;
} NodoArbol;

// Funciones del árbol
NodoArbol* crearNodoArbol(TipoNodoArbol tipo, float distancia);
void liberarArbol(NodoArbol *raiz);
TipoNodoArbol decidirAtaque(NodoArbol *raiz, float distancia);

// OPERACIONES DE LA COLA
void inicializarCola(Cola *cola);
int encolarEvento(Cola *cola, int evento);
int desencolarEvento(Cola *cola, int *evento);
int colaVacia(Cola *cola);
void liberarCola(Cola *cola);


// Operaciones de la lista
Nodo* crearNodo(int id);

int insertarNodo(Nodo **lista, int id);

Nodo* buscarNodo(Nodo *lista, int id);

int eliminarNodo(Nodo **lista, int id);

int contarNodos(Nodo *lista);

void mostrarLista(Nodo *lista);

void liberarLista(Nodo *lista);

void inicializarPila(Pila *pila);
int apilarEstado(Pila *pila, int estado);
int desapilarEstado(Pila *pila, int *estado);
int pilaVacia(Pila *pila);
void liberarPila(Pila *pila);

#endif