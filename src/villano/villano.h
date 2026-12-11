#ifndef VILLANO_H
#define VILLANO_H
#include "raylib.h"

typedef enum { VILLANO_SERIO = 0, VILLANO_FELIZ, VILLANO_ENOJADO, VILLANO_TRISTE } ExpresionVillano;

typedef struct { Model modelo; Texture2D textura; bool cargado; ExpresionVillano expresion; } Villano;

// Carga el rostro mallado y su textura generada por código.
bool InicializarVillano(Villano *villano);
// Cambia la expresión: SERIO, FELIZ, ENOJADO o TRISTE.
void CambiarExpresionVillano(Villano *villano, ExpresionVillano expresion);
// Dibuja el rostro en la escena 3D. La escala sugerida inicialmente es 1.0f.
void DibujarVillano(Villano *villano, Vector3 posicion, float escala, float rotacionY);
// Libera los recursos gráficos del villano.
void DescargarVillano(Villano *villano);
// Morphing continuo: llamar una vez por frame
void ActualizarVillano(Villano *villano, float dt);
// Grafo de conectividad de la malla facial
void DibujarGrafoVillano(Vector3 posicion, float escala);

#endif
