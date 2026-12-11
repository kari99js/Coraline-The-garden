#include <stdio.h>
#include <stdlib.h>
#include "estructuras.h"

// CREAR NODO
Nodo* crearNodo(int id) {

    Nodo *nuevo = malloc(sizeof(Nodo));

    if (nuevo == NULL) {
        return NULL;
    }

    nuevo->id = id;
    nuevo->siguiente = NULL;

    return nuevo;
}

// INSERTAR NODO
int insertarNodo(Nodo **lista, int id) {

    if (lista == NULL)
        {
            return 0;
        }

    // Evitar objetos repetidos
    if (buscarNodo(*lista, id) != NULL) {
        return 0;
    }

    Nodo *nuevo = crearNodo(id);

    if (nuevo == NULL) {
        return 0;
    }

    // Insertar al inicio de la lista
    nuevo->siguiente = *lista;
    *lista = nuevo;

    return 1;
}

// BUSCAR NODO
Nodo* buscarNodo(Nodo *lista, int id) {

    while (lista != NULL) {

        if (lista->id == id) {
            return lista;
        }

        lista = lista->siguiente;
    }

    return NULL;
}

// ELIMINAR NODO
int eliminarNodo(Nodo **lista, int id) {

    if (lista == NULL || *lista == NULL) {
        return 0;
    }

    if (*lista == NULL) {
        return 0;
    }

    Nodo *actual = *lista;
    Nodo *anterior = NULL;

    // Buscar el nodo
    while (actual != NULL && actual->id != id) {

        anterior = actual;
        actual = actual->siguiente;
    }

    // No se encontró
    if (actual == NULL) {
        return 0;
    }

    // Si es el primer nodo
    if (anterior == NULL) {
        *lista = actual->siguiente;
    }
    else {
        anterior->siguiente = actual->siguiente;
    }

    free(actual);

    return 1;
}

// CONTAR NODOS
int contarNodos(Nodo *lista) {

    int contador = 0;

    while (lista != NULL) {

        contador++;
        lista = lista->siguiente;
    }

    return contador;
}

// MOSTRAR LISTA
void mostrarLista(Nodo *lista) {

    while (lista != NULL) {

        printf("Objeto: %d\n", lista->id);

        lista = lista->siguiente;
    }
}

 // INICIALIZAR PILA
void inicializarPila(Pila *pila) {
    pila->cima = NULL;
}

// APILAR ESTADO
int apilarEstado(Pila *pila, int estado) {

    NodoPila *nuevo = malloc(sizeof(NodoPila));

    if (nuevo == NULL) {
        return 0;
    }

    nuevo->estado = estado;

    nuevo->siguiente = pila->cima;
    pila->cima = nuevo;

    return 1;
}

// DESAPILAR ESTADO
int desapilarEstado(Pila *pila, int *estado) {

    if (pilaVacia(pila)) {
        return 0;
    }

    NodoPila *temporal = pila->cima;

    *estado = temporal->estado;

    pila->cima = temporal->siguiente;

    free(temporal);

    return 1;
}

// COMPROBAR SI ESTA VACIA
int pilaVacia(Pila *pila) {
return pila == NULL || pila->cima == NULL;
}

// MOSTRAR CONTENIDO DE LA PILA
void mostrarPila(Pila *pila) {

    NodoPila *actual = pila->cima;

    printf("\n--- PILA DE ESTADOS ---\n");

    while (actual != NULL) {

        printf("Estado: %d\n", actual->estado);

        actual = actual->siguiente;
    }

    printf("-----------------------\n");
}


// INICIALIZAR COLA
void inicializarCola(Cola *cola) {
    cola->frente = NULL;
    cola->final = NULL;
}

// AGREGAR EVENTO A LA COLA
int encolarEvento(Cola *cola, int evento) {

    NodoCola *nuevo = malloc(sizeof(NodoCola));

    if (nuevo == NULL) {
        return 0;
    }

    nuevo->evento = evento;
    nuevo->siguiente = NULL;

    // Si la cola esta vacia
    if (colaVacia(cola)) {
        cola->frente = nuevo;
    }
    else {
        cola->final->siguiente = nuevo;
    }

    cola->final = nuevo;

    return 1;
}

// RETIRAR EVENTO DE LA COLA
int desencolarEvento(Cola *cola, int *evento) {

    if (colaVacia(cola) || evento == NULL) {
        return 0;
    }

    NodoCola *temporal = cola->frente;

    *evento = temporal->evento;

    cola->frente = temporal->siguiente;

    // Si se retiro el ultimo elemento
    if (cola->frente == NULL) {
        cola->final = NULL;
    }

    free(temporal);

    return 1;
}

// COMPROBAR SI LA COLA ESTA VACIA
int colaVacia(Cola *cola) {
    return cola == NULL || cola->frente == NULL;
}

// ===== FUNCIONES DEL ÁRBOL DE DECISIONES =====

// CREAR NODO
NodoArbol* crearNodoArbol(TipoNodoArbol tipo, float distancia)
{
    NodoArbol *nuevo = malloc(sizeof(NodoArbol));

    if (nuevo == NULL)
    {
        return NULL;
    }

    nuevo->tipo = tipo;
    nuevo->distanciaLimite = distancia;

    nuevo->izquierda = NULL;
    nuevo->derecha = NULL;

    return nuevo;
}
// ===== EVALUAR ÁRBOL DE DECISIONES =====
TipoNodoArbol decidirAtaque(NodoArbol *raiz, float distancia)
{
    if (raiz == NULL)
    {
        return ACCION_ATAQUE_ALCANCE;
    }

    // Evaluar el nodo de decisión
    if (raiz->tipo == NODO_DECISION_DISTANCIA)
    {
        if (distancia <= raiz->distanciaLimite)
        {
            if (raiz->izquierda != NULL)
                return raiz->izquierda->tipo;
        }
        else
        {
            if (raiz->derecha != NULL)
                return raiz->derecha->tipo;
        }
    }

    return raiz->tipo;
}

// LIBERAR ÁRBOL
void liberarArbol(NodoArbol *raiz)
{
    if (raiz == NULL)
    {
        return;
    }

    // Liberar primero el subárbol izquierdo
    liberarArbol(raiz->izquierda);

    // Liberar después el subárbol derecho
    liberarArbol(raiz->derecha);

    // Finalmente liberar el nodo actual
    free(raiz);
}


// LIBERAR MEMORIA DE LA COLA
void liberarCola(Cola *cola) {

    if (cola == NULL) {
        return;
    }

    while (!colaVacia(cola)) {

        NodoCola *temporal = cola->frente;

        cola->frente = temporal->siguiente;

        free(temporal);
    }

    cola->final = NULL;
}


// LIBERAR PILA
void liberarPila(Pila *pila) {

    while (!pilaVacia(pila)) {

        NodoPila *temporal = pila->cima;

        pila->cima = temporal->siguiente;

        free(temporal);
    }
}


// LIBERAR MEMORIA
void liberarLista(Nodo *lista) {

    while (lista != NULL) {

        Nodo *temporal = lista;

        lista = lista->siguiente;

        free(temporal);
    }
}