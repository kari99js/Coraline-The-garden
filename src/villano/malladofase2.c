#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <GL/glut.h>
#include <GL/glu.h>

#define TOTAL_NODOS 111

//variables para controlar la camara con el mouse
static float mouse_phi = 0.0f; //angulo de rotación vertical de la camara
static float mouse_theta = 0.0f; //angulo de rotación horizontal de la camara
int control_mouse = 1; //desactivar el uso del mouse 1 activaso 0 desactivado

//enum sirve para definir un conjunto de constantes con nombtes que representen un valor entero
enum { SERIO = 0, FELIZ = 1, ENOJADO = 2, TRISTE = 3 };
int opActual = SERIO;

int modo_alambre = 0;   
int sombreado_suave = 1;

#define TEX_WIDTH 128
#define TEX_HEIGHT 128

// Valores iniciales de la camara/modelo para "normalizar" 
#define ROT_INI    0.0f
#define TRAS_X_INI 0.0f
#define TRAS_Y_INI 0.0f
#define TRAS_Z_INI -3.8f
#define SCALE_INI  0.8f
#define SCALE_MIN  0.2f
#define SCALE_MAX  3.0f

static GLuint tex_rostro3D_id;
static GLfloat rot_x = ROT_INI;
static GLfloat rot_y = ROT_INI;
static GLfloat rot_z = ROT_INI;

static GLfloat tras_x = TRAS_X_INI;
static GLfloat tras_y = TRAS_Y_INI;
static GLfloat tras_z = TRAS_Z_INI;

static GLfloat scale = SCALE_INI;

/* Luz, componentes ambiental, difusa y especular */
const GLfloat light_ambient[] = {0.30f, 0.30f, 0.30f, 1.0f};
const GLfloat base_diffuse[] = { 0.85f, 0.85f, 0.85f, 1.0f};
const GLfloat base_specular[] = {0.35f, 0.35f, 0.35f, 1.0f};
static GLfloat light_position[] = {3.0f, 6.0f, 6.0f, 1.0f};
static float light_intensity = 1.0f;

/* Material, ambiente y difuso salen de glColor (GL_COLOR_MATERIAL),
   el especular y el brillo se fijan con glMaterialfv */
const GLfloat mat_specular[] = {0.30f, 0.30f, 0.30f, 1.0f};
const GLfloat mat_shininess[] = {35.0f};

typedef struct NodoVecino{
	int destino;
	struct NodoVecino *sig;
} NodoVecino;

typedef struct{
	float x,y,z;
	float u,v;
	float nx, ny, nz;       /* normal suavizada del vertice */
	const char *nombre;
	NodoVecino *adyancente; //esta es la cabeza de la lista de vecino

} Vertice;


Vertice grafo[TOTAL_NODOS];

void crear_vertice(int idx, float x, float y, float z, const char *nombre){
	grafo[idx].x = x;
	grafo[idx].y = y;
	grafo[idx].z = z;
    grafo[idx].nombre = nombre;

    /* coordenadas de textura normalizadas en [0,1] */
	grafo[idx].u = (x + 1.0f)/2.0f;
	grafo[idx].v = (y + 1.0f)/2.0f;

	grafo[idx].nx = 0.0f; grafo[idx].ny = 0.0f; grafo[idx].nz = 1.0f;
	grafo[idx].adyancente = NULL;
}

/*Cuando se llama la función conectar, se inserta un nodo al frente de la lista de vertices ya que este es su origen*/
void conectar(int origen, int destino){
	NodoVecino *nuevo = (NodoVecino *)malloc(sizeof(NodoVecino));
	nuevo->destino = destino;
	nuevo->sig = grafo[origen].adyancente;
	grafo[origen].adyancente = nuevo;
}


const float rostro3D[TOTAL_NODOS][3] ={
    { 0.008f,  0.900f,  0.190f}, // 0  FrenteSupCentro
    {-0.201f,  0.871f,  0.132f}, // 1  FrenteSupIzq
    { 0.221f,  0.866f,  0.132f}, // 2  FrenteSupDer
    {-0.361f,  0.730f,  0.131f}, // 3  FrenteAltaIzq
    { 0.346f,  0.728f,  0.131f}, // 4  FrenteAltaDer
    {-0.509f,  0.560f,  0.082f}, // 5  SienAltaIzq
    { 0.496f,  0.546f,  0.082f}, // 6  SienAltaDer
    {-0.476f,  0.466f,  0.147f}, // 7  CejaIzqExt
    { 0.463f,  0.431f,  0.147f}, // 8  CejaDerExt
    {-0.200f,  0.736f,  0.215f}, // 9  FrenteMediaIzq
    { 0.214f,  0.719f,  0.215f}, // 10 FrenteMediaDer
    {-0.004f,  0.651f,  0.275f}, // 11 FrenteCentro
    {-0.226f,  0.521f,  0.248f}, // 12 FrenteBajaIzq
    { 0.241f,  0.561f,  0.248f}, // 13 FrenteBajaDer
    {-0.017f,  0.416f,  0.317f}, // 14 CejaCentro
    {-0.411f,  0.403f,  0.236f}, // 15 CejaIzqMedia
    {-0.174f,  0.363f,  0.322f}, // 16 CejaIzqInt
    { 0.148f,  0.354f,  0.322f}, // 17 CejaDerInt
    { 0.374f,  0.389f,  0.236f}, // 18 CejaDerMedia
    {-0.568f,  0.284f,  0.101f}, // 19 SurcoParpIzqExt
    {-0.394f,  0.340f,  0.223f}, // 20 SurcoParpIzqMed
    {-0.123f,  0.274f,  0.296f}, // 21 SurcoParpIzqInt
    { 0.120f,  0.284f,  0.296f}, // 22 SurcoParpDerInt
    { 0.370f,  0.333f,  0.223f}, // 23 SurcoParpDerMed
    { 0.557f,  0.271f,  0.101f}, // 24 SurcoParpDerExt
    {-0.006f,  0.314f,  0.366f}, // 25 Entrecejo
    {-0.017f,  0.170f,  0.336f}, // 26 NarizRaiz
    {-0.474f,  0.116f,  0.127f}, // 27 OjoIzqComisuraExt
    {-0.417f,  0.221f,  0.159f}, // 28 OjoIzqParpSupExt
    {-0.247f,  0.199f,  0.209f}, // 29 OjoIzqParpSupInt
    {-0.156f,  0.072f,  0.249f}, // 30 OjoIzqComisuraInt
    {-0.370f,  0.073f,  0.166f}, // 31 OjoIzqParpInf
    { 0.156f,  0.069f,  0.249f}, // 32 OjoDerComisuraInt
    { 0.221f,  0.203f,  0.209f}, // 33 OjoDerParpSupInt
    { 0.370f,  0.221f,  0.159f}, // 34 OjoDerParpSupExt
    { 0.474f,  0.121f,  0.127f}, // 35 OjoDerComisuraExt
    { 0.370f,  0.061f,  0.166f}, // 36 OjoDerParpInf
    {-0.069f,  0.114f,  0.322f}, // 37 NarizPuenteIzq
    { 0.032f,  0.113f,  0.322f}, // 38 NarizPuenteDer
    {-0.079f, -0.039f,  0.371f}, // 39 NarizPuenteBajoIzq
    { 0.024f, -0.037f,  0.371f}, // 40 NarizPuenteBajoDer
    {-0.190f, -0.174f,  0.325f}, // 41 NarizAletaIzqAlta
    { 0.127f, -0.171f,  0.325f}, // 42 NarizAletaDerAlta
    {-0.121f, -0.221f,  0.430f}, // 43 NarizLadoIzq
    { 0.049f, -0.219f,  0.430f}, // 44 NarizLadoDer
    {-0.197f, -0.314f,  0.409f}, // 45 NarizAletaIzq
    { 0.118f, -0.322f,  0.409f}, // 46 NarizAletaDer
    {-0.037f, -0.327f,  0.507f}, // 47 NarizPunta
    {-0.627f,  0.226f,  0.059f}, // 48 SienIzq
    {-0.670f, -0.049f,  0.045f}, // 49 CaraIzqAncho
    {-0.611f, -0.349f,  0.064f}, // 50 MejillaIzqBaja
    {-0.556f, -0.533f,  0.054f}, // 51 MandibulaIzqAlta
    {-0.436f, -0.699f,  0.104f}, // 52 MandibulaIzq
    { 0.621f,  0.183f,  0.059f}, // 53 SienDer
    { 0.670f,  0.001f,  0.045f}, // 54 CaraDerAncho
    { 0.594f, -0.329f,  0.064f}, // 55 MejillaDerBaja
    { 0.531f, -0.523f,  0.054f}, // 56 MandibulaDerAlta
    { 0.374f, -0.709f,  0.104f}, // 57 MandibulaDer
    {-0.230f, -0.851f,  0.318f}, // 58 MentonIzq
    { 0.166f, -0.851f,  0.318f}, // 59 MentonDer
    {-0.023f, -0.900f,  0.273f}, // 60 PuntaMenton
    {-0.601f,  0.087f,  0.081f}, // 61 MejillaIzqAlta
    {-0.574f, -0.239f,  0.139f}, // 62 MejillaIzqMedia
    { 0.557f, -0.242f,  0.139f}, // 63 MejillaDerMedia
    {-0.531f, -0.153f,  0.209f}, // 64 PomuloIzq
    { 0.514f, -0.166f,  0.209f}, // 65 PomuloDer
    {-0.434f, -0.442f,  0.147f}, // 66 SurcoNasoIzq
    { 0.390f, -0.459f,  0.147f}, // 67 SurcoNasoDer
    {-0.115f, -0.480f,  0.322f}, // 68 LabioSupPicoIzq
    { 0.025f, -0.485f,  0.322f}, // 69 LabioSupPicoDer
    {-0.045f, -0.497f,  0.330f}, // 70 LabioSupCentro (hundido)
    {-0.300f, -0.545f,  0.250f}, // 71 ComisuraLabIzq (más larga)
    { 0.231f, -0.552f,  0.250f}, // 72 ComisuraLabDer (más larga)
    {-0.140f, -0.615f,  0.331f}, // 73 LabioInfIzq
    { 0.052f, -0.615f,  0.331f}, // 74 LabioInfDer
    {-0.310f, -0.694f,  0.200f}, // 75 BarbillaIzq
    {-0.040f, -0.700f,  0.264f}, // 76 BarbillaCentro
    { 0.251f, -0.706f,  0.200f}, // 77 BarbillaDer
    {-0.045f, -0.547f,  0.340f}, // 78 BordeInternoLabioSup

    {-0.276f,  0.073f,  0.193f}, // 79 OjoIzqParpInf
    { 0.276f,  0.062f,  0.193f}, // 80 OjoDerParpInf
    // anillo lateral cráneo/mandíbula hacia atrás (Z < 0)
    { 0.008f,  0.920f, -0.075f}, // 81 LatFrenteSupCentro
    {-0.203f,  0.891f, -0.080f}, // 82 LatFrenteSupIzq
    {-0.371f,  0.748f, -0.095f}, // 83 LatFrenteAltaIzq
    {-0.532f,  0.573f, -0.115f}, // 84 LatSienAltaIzq
    {-0.655f,  0.231f, -0.135f}, // 85 LatSienIzq
    {-0.700f, -0.049f, -0.142f}, // 86 LatCaraIzq
    {-0.646f, -0.351f, -0.138f}, // 87 LatMejillaIzq
    {-0.582f, -0.536f, -0.125f}, // 88 LatMandibulaAltaIzq
    {-0.457f, -0.686f, -0.100f}, // 89 LatMandibulaIzq
    {-0.238f, -0.839f, -0.035f}, // 90 LatMentonIzq
    {-0.023f, -0.895f, -0.007f}, // 91 LatBajoMenton
    { 0.190f, -0.839f, -0.035f}, // 92 LatMentonDer
    { 0.410f, -0.697f, -0.100f}, // 93 LatMandibulaDer
    { 0.563f, -0.526f, -0.125f}, // 94 LatMandibulaAltaDer
    { 0.633f, -0.332f, -0.138f}, // 95 LatMejillaDer
    { 0.700f,  0.001f, -0.142f}, // 96 LatCaraDer
    { 0.651f,  0.188f, -0.135f}, // 97 LatSienDer
    { 0.522f,  0.558f, -0.115f}, // 98 LatSienAltaDer
    { 0.359f,  0.746f, -0.095f}, // 99 LatFrenteAltaDer
    { 0.218f,  0.886f, -0.080f}, // 100 LatFrenteSupDer
    {-0.045f, -0.390f,  0.369f}, // 101 Subnasal
    {-0.045f, -0.535f,  0.388f}, // 102 LabioSupMedio
    {-0.045f, -0.598f,  0.372f}, // 103 LabioInfMedio
    { 0.601f,  0.087f,  0.081f}, // 104 MejillaDerAlta
    {-0.080f, -0.440f,  0.360f}, // 105 FiltrumCrestaIzq
    {-0.010f, -0.442f,  0.360f}, // 106 FiltrumCrestaDer
    {-0.045f, -0.445f,  0.336f}, // 107 FiltrumSurco (centro hundido)
    {-0.045f, -0.575f,  0.345f}, // 108 BordeInternoLabioInf

    //apartado entre la nariz y boca
    {-0.115f, -0.440f,  0.322f}, // 109 NarizBaseIzq
    { 0.025f, -0.440f,  0.322f}, // 110 NarizBaseDer
};

/* Nombres anatómicos de cada nodo */
const char *nombres[TOTAL_NODOS]= {
    "FrenteSupCentro","FrenteSupIzq","FrenteSupDer","FrenteAltaIzq",
    "FrenteAltaDer","SienAltaIzq","SienAltaDer",                      // 0-6
    "CejaIzqExt","CejaDerExt",                                        // 7-8
    "FrenteMediaIzq","FrenteMediaDer","FrenteCentro",
    "FrenteBajaIzq","FrenteBajaDer",                                  // 9-13
    "CejaCentro","CejaIzqMedia","CejaIzqInt",
    "CejaDerInt","CejaDerMedia",                                      // 14-18
    "SurcoParpIzqExt","SurcoParpIzqMed","SurcoParpIzqInt",
    "SurcoParpDerInt","SurcoParpDerMed","SurcoParpDerExt",            // 19-24
    "Entrecejo","NarizRaiz",                                          // 25-26
    "OjoIzqComisuraExt","OjoIzqParpSupExt","OjoIzqParpSupInt",
    "OjoIzqComisuraInt","OjoIzqParpInf",                              // 27-31
    "OjoDerComisuraInt","OjoDerParpSupInt","OjoDerParpSupExt",
    "OjoDerComisuraExt","OjoDerParpInf",                              // 32-36
    "NarizPuenteIzq","NarizPuenteDer","NarizPuenteBajoIzq",
    "NarizPuenteBajoDer","NarizAletaIzqAlta","NarizAletaDerAlta",
    "NarizLadoIzq","NarizLadoDer","NarizAletaIzq",
    "NarizAletaDer","NarizPunta",                                     // 37-47
    "SienIzq","CaraIzqAncho","MejillaIzqBaja",
    "MandibulaIzqAlta","MandibulaIzq",                                // 48-52
    "SienDer","CaraDerAncho","MejillaDerBaja",
    "MandibulaDerAlta","MandibulaDer",                                // 53-57
    "MentonIzq","MentonDer","PuntaMenton",                            // 58-60
    "MejillaIzqAlta","MejillaIzqMedia","MejillaDerMedia",
    "PomuloIzq","PomuloDer",                                          // 61-65
    "SurcoNasoIzq","SurcoNasoDer",                                    // 66-67
    "LabioSupPicoIzq","LabioSupPicoDer","LabioSupCentro",
    "ComisuraLabIzq","ComisuraLabDer",
    "LabioInfIzq","LabioInfDer",                                      // 68-74
    "BarbillaIzq","BarbillaCentro","BarbillaDer",                     // 75-77
    "BordeInternoLabioSup",                                           // 78
    "OjoIzqParpInf2","OjoDerParpInf2",                                // 79-80
    "LatFrenteSupCentro","LatFrenteSupIzq","LatFrenteAltaIzq",
    "LatSienAltaIzq","LatSienIzq","LatCaraIzq","LatMejillaIzq",
    "LatMandibulaAltaIzq","LatMandibulaIzq","LatMentonIzq",
    "LatBajoMenton","LatMentonDer","LatMandibulaDer",
    "LatMandibulaAltaDer","LatMejillaDer","LatCaraDer",
    "LatSienDer","LatSienAltaDer","LatFrenteAltaDer",
    "LatFrenteSupDer",                                                // 81-100
    "Subnasal","LabioSupMedio","LabioInfMedio",                       // 101-103
    "MejillaDerAlta",                                                 // 104
    "FiltrumCrestaIzq","FiltrumCrestaDer","FiltrumSurco",             // 105-107
    "BordeInternoLabioInf",                                           // 108
    "NarizBaseIzq","NarizBaseDer"                                     // 109-110
};

const int conexiones[][2] ={
    //contorno del rostro3D
    {0,1},{1,3},{3,5},{5,48},{48,49},{49,50},{50,51},{51,52},{52,58},{58,60},
    {60,59},{59,57},{57,56},{56,55},{55,54},{54,53},{53,6},{6,4},{4,2},{2,0},

    //frente y triangulaciones
    {0,9},{0,11},{0,10},{1,9},{1,11},{2,10},{2,11},{3,9},{3,7},{3,15},{3,12},
    {4,10},{4,13},{4,18},{4,8},{9,11},{9,12},{9,15},{10,11},{10,13},{11,12},
    {11,13},{11,14},{11,16},{11,17},{12,7},{12,14},{12,15},{12,16},{13,8},
    {13,14},{13,17},{13,18},{5,7},{6,8},

    //cejas
    {7,15},{15,16},{16,14},{14,17},{17,18},{18,8},

    //entrecejo y puente de la nariz
    {14,25},{16,25},{17,25},{16,21},{17,22},{21,25},{22,25},{25,26},

    //surco del parpado y sien izq
    {7,19},{15,19},{19,20},{19,28},{19,27},{19,48},
    {20,21},{20,28},{20,29},{21,29},{21,26},{21,30},{21,37},
    //surco del parpado y sien der
    {8,24},{18,24},{24,23},{24,34},{24,35},{24,53},
    {23,22},{23,34},{23,33},{22,33},{22,26},{22,32},{22,38},

    //ojo izq y ojo der
    {28,29},{29,30},{31,27},{27,28},
    {32,33},{33,34},{34,35},{35,36},
    {31,79},{79,30},{80,36},{80,32},

    //nariz
    {26,37},{26,38},{37,39},{37,41},{37,30},{38,40},{38,42},{38,32},
    {30,39},{32,40},{30,41},{32,42},{39,41},{40,42},{39,43},{40,44},
    {41,43},{42,44},{43,45},{43,47},{44,46},{44,47},
    {45,68},{45,109},{46,69},{46,110},{47,109},{47,110},{68,70},{69,70},
    {109,68},{110,69},{109,105},{110,106},
    {41,64},{41,66},{42,65},{42,67},{45,66},{45,71},{46,67},{46,72},

    //ojos hacia los pomulos
    {30,64},{31,64},{27,64},{27,61},{27,48},
    {32,65},{36,65},{35,65},{35,53},

    //mejillas y pomulos
    {48,61},{61,49},{61,64},{49,64},{49,62},{62,64},{62,50},{62,66},{64,66},
    {64,71},{50,66},{51,66},{52,66},{52,75},{66,75},{66,71},
    {53,65},{54,65},{54,63},{63,65},{63,55},{63,67},{65,67},{65,72},
    {55,67},{56,67},{57,67},{57,77},{67,77},{67,72},

    //boca (contorno de labios) y barbilla
    {71,68},{71,73},{73,74},{74,72},{72,69},
    {71,75},{73,75},{73,76},{74,76},{74,77},{72,77},{75,76},{76,77},
    {75,58},{76,58},{76,60},{76,59},{77,59},{74,59},{71,72},{71,78},{78,72},

    // anillo lateral
    {81,82},{82,83},{83,84},{84,85},{85,86},{86,87},{87,88},{88,89},{89,90},{90,91},
    {91,92},{92,93},{93,94},{94,95},{95,96},{96,97},{97,98},{98,99},{99,100},{100,81},
    // contorno -> anillo lateral
    {0,81},{1,82},{3,83},{5,84},{48,85},{49,86},{50,87},{51,88},{52,89},{58,90},
    {60,91},{59,92},{57,93},{56,94},{55,95},{54,96},{53,97},{6,98},{4,99},{2,100},

    // nariz-labio, filtrum y labios
    {47,101},{101,105},{101,106},{101,107},{47,105},{47,106},
    {105,68},{105,70},{105,107},{106,69},{106,70},{106,107},{107,70},
    {70,102},{102,78},{71,102},{72,102},
    {78,103},{73,103},{74,103},
    // abertura de la boca (zona blanca)
    {71,108},{108,72},{78,108},{108,103},{73,108},{74,108}
};

const int triangulos[][3] ={
    {0,1,9},{0,10,2},{0,9,11},{0,11,10},{1,3,9},{2,10,4},
    {3,5,7},{3,7,12},{3,12,9},{4,8,6},{4,13,8},{4,10,13},

    {7,15,12},{7,19,15},{8,13,18},{8,18,24},{9,12,11},{10,11,13},
    {11,12,14},{11,14,13},{12,16,14},{12,15,16},{13,14,17},{13,17,18},

    {14,16,25},{14,25,17},{16,21,25},{17,25,22},{19,28,20},{19,48,27},
    {19,27,28},{20,29,21},{20,28,29},{21,26,25},{21,37,26},{21,29,30},
    {21,30,37},{22,32,33},{22,38,32},{22,33,23},{22,25,26},{22,26,38},
    {23,34,24},{23,33,34},{24,34,35},{24,35,53},{27,48,61},{27,61,64},
    {27,64,31},{30,39,37},{30,41,39},{30,64,41},{32,38,40},{32,40,42},
    {32,42,65},{35,36,65},{35,65,53},{39,41,43},{40,44,42},{41,64,66},
    {42,67,65},{45,66,71},{45,71,68},{46,72,67},{46,69,72},{48,49,61},
    {49,50,62},{49,64,61},{49,62,64},{50,51,66},{50,66,62},{51,52,66},
    {52,58,75},{52,75,66},{53,65,54},{54,65,63},{54,63,55},{55,67,56},
    {55,63,67},{56,67,57},{57,67,77},{57,77,59},{58,76,75},{58,60,76},
    {59,74,76},{59,77,74},{59,76,60},{62,66,64},{63,65,67},{66,75,71},
    {67,72,77},{71,75,73},{72,74,77},{73,76,74},{73,75,76},

    // sienes
    {5,7,19},{5,19,48},{6,8,24},{6,24,53},

    // debajo de los ojos
    {31,79,64},{79,30,64},{36,80,65},{80,32,65},

    // puente y raíz de la nariz
    {26,37,38},{37,39,38},{38,39,40},

    // laterales y base de la nariz
    {39,43,40},{40,43,44},{43,44,47},
    {41,43,45},{41,45,66},{42,44,46},{42,46,67},
    {43,45,47},{44,46,47},
    // entre nariz y labio superior
    {45,47,109},{46,47,110},{45,109,68},{46,110,69},

    // labio superior
    {71,68,70},{70,69,72},

    // labio inferior (usa el borde interno inferior 108)
    {71,73,108},{74,108,72},

    // ojo izquierdo
    {27,28,31},{28,29,79},{28,79,31},{29,30,79},
    // ojo derecho
    {32,33,80},{33,34,80},{34,35,36},{34,36,80},

    // filtrum (dos crestas y surco central) + base de la nariz
    {47,109,105},{109,68,105},{47,105,101},{101,105,107},{105,68,70},{105,70,107},
    {47,101,106},{47,110,106},{110,69,106},{101,107,106},{107,70,106},{106,70,69},
    // labio superior (cierra el hueco entre 71, 70 y 72)
    {71,70,102},{70,72,102},{71,102,78},{102,72,78},

    // labio inferior
    {73,108,103},{108,74,103},{73,103,74},

    // ABERTURA DE LA BOCA (zona blanca de los dientes)
    {71,78,108},{78,72,108},

    // lados de la cabeza (contorno -> anillo lateral)
    {0,1,81},{1,82,81},{1,3,82},{3,83,82},{3,5,83},{5,84,83},{5,48,84},{48,85,84},
    {48,49,85},{49,86,85},{49,50,86},{50,87,86},{50,51,87},{51,88,87},{51,52,88},{52,89,88},
    {52,58,89},{58,90,89},{58,60,90},{60,91,90},{60,59,91},{59,92,91},{59,57,92},{57,93,92},
    {57,56,93},{56,94,93},{56,55,94},{55,95,94},{55,54,95},{54,96,95},{54,53,96},{53,97,96},
    {53,6,97},{6,98,97},{6,4,98},{4,99,98},{4,2,99},{2,100,99},{2,0,100},{0,81,100},

    //ceja
    {19,15,20},{15,20,16},{21,20,16},  {17,22,18},{18,22,23},{23,18,24}
};

const int TOTAL_TRIANGULOS = sizeof(triangulos) / sizeof(triangulos[0]);
#define MAX_TRI 400
static int region_tri[MAX_TRI];

/* Copia de trabajo de los triangulos con orden de vertices corregido,
   de modo que la normal (producto cruz) siempre apunte hacia afuera */
static int tri[MAX_TRI][3];

//colorear ciertas zonas en la cara
enum { R_PIEL = 0, R_CEJA, R_OJO, R_LABIO, R_DIENTES, TOTAL_REGIONES };

static const float colores[TOTAL_REGIONES][3] = {
    {1.0f, 1.0f, 1.0f},      // piel 
    {0.0f, 0.0f, 0.0f},      // cejas
    {0.95f, 0.95f, 0.95f},   // ojos
    {0.0f, 0.0f, 0.0f},      // labios
    {1.0f, 1.0f, 1.0f}       // dientes (blanco)
};
 //arreglos para delimitar los triangulos que serán pintados por medio de los vertices que unen a las partes
static const int set_ceja[]    = {19,15,20,16,21,17,22,18,23,24};
static const int set_ojo[]     = {27,28,29,30,31,32,33,34,35,36,79,80};
static const int set_labio[]   = {68,69,70,71,72,73,74,78,103,102,108};
static const int set_dientes[] = {71,72,78,108};

//cuenta cuantos vertices de un triangulo pertenecen a la lista
static int contar_en(const int *t, const int *lista, int n){
    int c = 0;
    for (int k = 0; k < 3; k++)
        for (int j = 0; j < n; j++)
            if (t[k] == lista[j]) { c++; break; }
    return c;
}

//clasifica a que región pertenece cada triangulo
void clasificar_triangulos(void){
    //calcula los puntos de cada región
    int n_ceja = sizeof(set_ceja) / sizeof(set_ceja[0]);
    int n_ojo  = sizeof(set_ojo)  / sizeof(set_ojo[0]);
    int n_lab  = sizeof(set_labio) / sizeof(set_labio[0]);
    int n_dien = sizeof(set_dientes) / sizeof(set_dientes[0]);

    //revisa las triangulaciones de manera individual para tomar sus vertices
    for (int i = 0; i < TOTAL_TRIANGULOS && i < MAX_TRI; i++){
        const int *t = triangulos[i];
        if (contar_en(t, set_dientes, n_dien) == 3) region_tri[i] = R_DIENTES;
        else if (contar_en(t, set_ojo, n_ojo)  == 3) region_tri[i] = R_OJO;
        else if (contar_en(t, set_labio, n_lab)  == 3) region_tri[i] = R_LABIO;
        else if (contar_en(t, set_ceja, n_ceja) == 3) region_tri[i] = R_CEJA;
        else region_tri[i] = R_PIEL;
    }
}


void calcular_normal_triangulo(Vertice p1, Vertice p2, Vertice p3, float *normal)
{
    float v1x = p2.x - p1.x, v1y = p2.y - p1.y, v1z = p2.z - p1.z;
    float v2x = p3.x - p1.x, v2y = p3.y - p1.y, v2z = p3.z - p1.z;

    // Producto cruz (v1 x v2)
    normal[0] = v1y * v2z - v1z * v2y;
    normal[1] = v1z * v2x - v1x * v2z;
    normal[2] = v1x * v2y - v1y * v2x;

    // Normalización
    float len = sqrtf(normal[0]*normal[0] + normal[1]*normal[1] + normal[2]*normal[2]);
    if (len > 1e-5f)
    {
        normal[0] /= len;
        normal[1] /= len;
        normal[2] /= len;
    }
}

/* Revisa cada triangulo, si su normal apunta hacia adentro de la cabeza
   respecto a un centro interno, invierte el orden de dos vertices
   asi todas las normales quedan hacia afuera y el bobinado es consistente */
void orientar_triangulos(void){
    const float cx = 0.0f, cy = 0.0f, cz = -0.25f;  // centro aproximado de la cabeza

    for (int i = 0; i < TOTAL_TRIANGULOS && i < MAX_TRI; i++){
        tri[i][0] = triangulos[i][0];
        tri[i][1] = triangulos[i][1];
        tri[i][2] = triangulos[i][2];

        Vertice a = grafo[tri[i][0]];
        Vertice b = grafo[tri[i][1]];
        Vertice c = grafo[tri[i][2]];

        float n[3];
        calcular_normal_triangulo(a, b, c, n);

        float mx = (a.x + b.x + c.x) / 3.0f - cx;
        float my = (a.y + b.y + c.y) / 3.0f - cy;
        float mz = (a.z + b.z + c.z) / 3.0f - cz;

        if (n[0]*mx + n[1]*my + n[2]*mz < 0.0f){
            int tmp = tri[i][1];
            tri[i][1] = tri[i][2];
            tri[i][2] = tmp;
        }
    }
}

/* Normal suavizada por vertice promedio de las normales de las caras que
   lo comparten, se usa con GL_SMOOTH para dar curvatura al rostro, aquí me apoye igualmente de la ia, ya que no sabía como aplicarlo a la escala de la cara*/
void calcular_normales_vertice(void){
    int i;
    for (i = 0; i < TOTAL_NODOS; i++){
        grafo[i].nx = 0.0f; grafo[i].ny = 0.0f; grafo[i].nz = 0.0f;
    }

    for (i = 0; i < TOTAL_TRIANGULOS && i < MAX_TRI; i++){
        float n[3];
        calcular_normal_triangulo(grafo[tri[i][0]], grafo[tri[i][1]], grafo[tri[i][2]], n);
        for (int k = 0; k < 3; k++){
            grafo[tri[i][k]].nx += n[0];
            grafo[tri[i][k]].ny += n[1];
            grafo[tri[i][k]].nz += n[2];
        }
    }

    for (i = 0; i < TOTAL_NODOS; i++){
        float len = sqrtf(grafo[i].nx*grafo[i].nx + grafo[i].ny*grafo[i].ny + grafo[i].nz*grafo[i].nz);
        if (len > 1e-5f){
            grafo[i].nx /= len; grafo[i].ny /= len; grafo[i].nz /= len;
        } else {
            grafo[i].nx = 0.0f; grafo[i].ny = 0.0f; grafo[i].nz = 1.0f;
        }
    }
}

void construir_grafo(void){
	int i;
	for (i = 0; i < TOTAL_NODOS; i++){
		crear_vertice(i, rostro3D[i][0], rostro3D[i][1], rostro3D[i][2], nombres[i]);
	}

	int total_lineas = sizeof(conexiones)/sizeof(conexiones[0]);
	for (i = 0; i < total_lineas; i++){
		//se recorre el arreglo, se llama a la función conectar porpares
		conectar(conexiones[i][0], conexiones[i][1]);
	}
}


static int limitar255(float v){
	if (v < 0.0f) return 0;
	if (v > 255.0f) return 255;
	return (int)v;
}

/* Piel palida de porcelana (la Otra Madre) con un ligero rubor en las mejillas
   y sombras grisaceas alrededor de los ojos. Las coordenadas (u,v) de cada
   vertice son u=(x+1)/2, v=(y+1)/2, por eso las zonas se ubican con ellas. */
void cargar_textura(void)
{
	static GLubyte imagen[TEX_HEIGHT][TEX_WIDTH][3];

	for(int i = 0; i < TEX_HEIGHT; i++)
	{
		for(int j = 0; j < TEX_WIDTH; j++)
		{
			float u = (float)j / (TEX_WIDTH - 1);
			float v = (float)i / (TEX_HEIGHT - 1);

			// tono base palido
			float r = 238.0f, g = 224.0f, b = 216.0f;

			// grano muy suave (determinista)
			int ruido = ((i * 131 + j * 71) ^ (i * j)) % 7 - 3;
			r += ruido; g += ruido; b += ruido;

			// rubor en las mejillas
			float dI = (u-0.25f)*(u-0.25f) + (v-0.40f)*(v-0.40f);
			float dD = (u-0.75f)*(u-0.75f) + (v-0.40f)*(v-0.40f);
			float rub = expf(-dI / 0.010f) + expf(-dD / 0.010f);
			r += 8.0f * rub; g -= 22.0f * rub; b -= 18.0f * rub;

			// sombras alrededor de los ojos
			float eI = (u-0.35f)*(u-0.35f) + (v-0.575f)*(v-0.575f);
			float eD = (u-0.65f)*(u-0.65f) + (v-0.575f)*(v-0.575f);
			float som = expf(-eI / 0.006f) + expf(-eD / 0.006f);
			r -= 45.0f * som; g -= 40.0f * som; b -= 25.0f * som;

			imagen[i][j][0] = (GLubyte)limitar255(r);
			imagen[i][j][1] = (GLubyte)limitar255(g);
			imagen[i][j][2] = (GLubyte)limitar255(b);
		}
	}

	glGenTextures(1, &tex_rostro3D_id);
	glBindTexture(GL_TEXTURE_2D, tex_rostro3D_id);

	//Parámetros de textura y filtrado
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

	//Cargar los bytes
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEX_WIDTH, TEX_HEIGHT, 0,
		GL_RGB, GL_UNSIGNED_BYTE, imagen);
}

void observer_motion(int x, int y)
{
    if (control_mouse == 0)
        return;

    int ancho = glutGet(GLUT_WINDOW_WIDTH);
    int alto = glutGet(GLUT_WINDOW_HEIGHT);

    if (ancho == 0 || alto == 0)
        return;

    mouse_phi = -180.0f + 360.0f * (float)x / ancho;
    mouse_theta = -90.0f + 180.0f * (float)y / alto;

    glutPostRedisplay();
}

void init(void) {

    glClearColor(0.10f, 0.10f, 0.12f, 1.0f);

    // Z-Buffer
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);

    // Sombreado suave interpola las normales/colores entre vertices
    glShadeModel(GL_SMOOTH);

    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    // Material componente especular y brillo
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mat_specular);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SHININESS, mat_shininess);

    // Activar iluminación
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    // Permitir iluminación en ambas caras
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);

    // Configuración de la luz
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, base_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, base_specular);

    // Textura
    glEnable(GL_TEXTURE_2D);

    glTexEnvi(
        GL_TEXTURE_ENV,
        GL_TEXTURE_ENV_MODE,
        GL_MODULATE
    );

    cargar_textura();
}

void imprimir_nombres(void){
	int i;
	printf(" Lista de nombres (%d)\n", TOTAL_NODOS);
	printf("%-5s %-20s %10s %10s\n", "ID", "Nombre", "X", "Y");

	for (i = 0; i < TOTAL_NODOS; i++){
		printf("%-5d %-20s %10.2f %10.2f\n", i, grafo[i].nombre, grafo[i].x, grafo[i].y);
	}
}

//en esta parte, me ayude de la IA, ya que agregue más puntos y tenía que modificar las expresiones tomando en cuenta los nuevos puntos
void extresiones(int op){
	int i;

	for (i = 0; i < TOTAL_NODOS; i++){
		//destino     origen
		grafo[i].x = rostro3D[i][0];
		grafo[i].y = rostro3D[i][1];
	}

	switch (op){
		case FELIZ:
			//x - o + se mueve a los lados, y - o + se mueve para arriba o abajo
			grafo[70].y += 0.01;
			grafo[71].x -= 0.05f; grafo[71].y += 0.09f;   // comisura izq
			grafo[72].x += 0.05f; grafo[72].y += 0.09f;   // comisura der

			//el labio superior acompaña el arco de la sonrisa
			grafo[68].x -= 0.01f; grafo[68].y += 0.04f;
			grafo[69].x += 0.01f; grafo[69].y += 0.04f;
			grafo[70].y += 0.03f;

			//labio inferior sigue el mismo movimiento boca entreabierta
			grafo[73].x -= 0.02f; grafo[73].y += 0.03f;
			grafo[74].x += 0.02f; grafo[74].y += 0.03f;

			//a barbilla sube un poco con el arco
			grafo[75].y += 0.04f; grafo[77].y += 0.04f;
			grafo[76].y += 0.03f;

			//pomulos ligeramnte elebados
			grafo[66].x -= 0.02f; grafo[66].y += 0.06f;   // surco nasolabial izq
			grafo[67].x += 0.02f; grafo[67].y += 0.06f;   // surco nasolabial der
			grafo[64].y += 0.05f; grafo[65].y += 0.05f;   // pómulos
			grafo[62].y += 0.03f; grafo[63].y += 0.03f;
			grafo[61].y += 0.02f;

			//parpados inferiores suben
			grafo[31].y += 0.03f; grafo[36].y += 0.03f;
			grafo[27].y += 0.015f; grafo[35].y += 0.015f;
			grafo[79].y +=0.03; grafo[80].y +=0.03;

			// cejas liegramente levantadas
			grafo[15].y += 0.02f; grafo[16].y += 0.02f;
			grafo[17].y += 0.02f; grafo[18].y += 0.02f;
			grafo[7].y  += 0.015f; grafo[8].y  += 0.015f;
			grafo[14].y += 0.02f;

			//aletas de la nariz
			grafo[45].x -= 0.01f; grafo[46].x += 0.01f;
			break;

		case ENOJADO:
			// Cejas inclinación hacia el centro
			grafo[16].x += 0.03f; grafo[16].y -= 0.07f;  // ceja izq extremo interno
			grafo[17].x -= 0.03f; grafo[17].y -= 0.07f;  // ceja der extremo interno
			grafo[14].y -= 0.04f; // centro de las cejas
			grafo[15].y -= 0.03f;
			grafo[18].y -= 0.03f;
			grafo[7].y  -= 0.005f;
			grafo[8].y  -= 0.005f;

			//frente baja y fruncimiento de la frente
			grafo[12].y -= 0.02f; grafo[13].y -= 0.02f;
			grafo[25].y -= 0.02f;

			//surco y pqrpados superiores bajan
			grafo[21].y -= 0.03f; grafo[22].y -= 0.03f;
			grafo[20].y -= 0.02f; grafo[23].y -= 0.02f;
			grafo[29].y -= 0.03f; grafo[33].y -= 0.03f;
			grafo[28].y -= 0.02f; grafo[34].y -= 0.02f;

			//aletas de la nariz un poco más abiertas
			grafo[45].x -= 0.015f; grafo[45].y += 0.01f;
			grafo[46].x += 0.015f; grafo[46].y += 0.01f;

			//boca tensa, apretar las comisuras
			grafo[71].x += 0.02f; grafo[71].y -= 0.03f;
			grafo[72].x -= 0.02f; grafo[72].y -= 0.03f;
			grafo[68].y -= 0.02f; grafo[69].y -= 0.02f;  // labio superior se aplana
			grafo[70].y -= 0.015f;
			grafo[73].y += 0.02f; grafo[74].y += 0.02f;  // labio inferior se aplana
			grafo[76].y += 0.02f;                        // barbilla se frunce
			grafo[75].y += 0.015f; grafo[77].y += 0.015f;
			break;

		case TRISTE:
			// Comisuras de los labios caen
			grafo[71].x += 0.01f; grafo[71].y -= 0.07f;
			grafo[72].x -= 0.01f; grafo[72].y -= 0.07f;
			grafo[68].y -= 0.02f; grafo[69].y -= 0.02f;
			grafo[70].y -= 0.01f;

			// Labio inferior y barbilla se empujan hacia arriba
			grafo[73].y += 0.00f; grafo[74].y += 0.00f;
			grafo[75].y += 0.03f; grafo[77].y += 0.03f;
			grafo[76].y += 0.03f;

			// Surcos nasolabiales caen junto con la boca
			grafo[66].y -= 0.03f; grafo[67].y -= 0.03f;

			//elevación intrena de las cejas
			grafo[16].x += 0.01f; grafo[16].y += 0.06f;  // ceja izq extremo interno
			grafo[17].x -= 0.01f; grafo[17].y += 0.06f;  // ceja der extremo interno
			grafo[14].y += 0.05f;
			grafo[15].y += 0.03f; grafo[18].y += 0.03f;
			grafo[7].y  -= 0.02f; grafo[8].y  -= 0.02f;  // extremos externos bajan
			grafo[12].y += 0.03f; grafo[13].y += 0.03f;  // la frente se arruga hacia arriba

			//párpados superiores caidos
			grafo[28].y -= 0.02f; grafo[34].y -= 0.02f;
			grafo[29].y -= 0.025f; grafo[33].y -= 0.025f;
			grafo[27].y -= 0.01f; grafo[35].y -= 0.01f;

			//ceja parte superior inclinadas
			grafo[15].y -=0.02f; grafo[16].y -= 0.03f; //ojo izq
			grafo[17].y -=0.02f;grafo[18].y -= 0.03f; //ojo der
			break;


		case SERIO:
		default:
			break;
	}

	float d70x = grafo[70].x - rostro3D[70][0];
	float d70y = grafo[70].y - rostro3D[70][1];
	float d68x = grafo[68].x - rostro3D[68][0];
	float d68y = grafo[68].y - rostro3D[68][1];
	float d69x = grafo[69].x - rostro3D[69][0];
	float d69y = grafo[69].y - rostro3D[69][1];
	float d7374y = ((grafo[73].y - rostro3D[73][1]) +
	                (grafo[74].y - rostro3D[74][1])) / 2.0f;

	grafo[101].x += 0.5f*d70x;  grafo[101].y += 0.5f*d70y;   // subnasal
	grafo[105].x += 0.6f*d68x;  grafo[105].y += 0.6f*d68y;   // cresta filtrum izq
	grafo[106].x += 0.6f*d69x;  grafo[106].y += 0.6f*d69y;   // cresta filtrum der
	grafo[107].x += 0.6f*d70x;  grafo[107].y += 0.6f*d70y;   // surco filtrum
	grafo[102].x += d70x;       grafo[102].y += d70y;        // labio sup medio
	grafo[103].y += d7374y;                                  // labio inf medio


	grafo[109].x += 0.5f*d68x;  grafo[109].y += 0.5f*d68y;
	grafo[110].x += 0.5f*d69x;  grafo[110].y += 0.5f*d69y;

	//apertura de la boca (zona blanca de los dientes
	float apertura;
	switch (op){
		case FELIZ: apertura = 0.045f; break;   // sonrisa con dientes
		case ENOJADO:apertura = 0.0f; break;   // dientes apretados
		case TRISTE:apertura = 0.0f; break;
		default:apertura = 0.028f; break;   // SERIO
	}
	float yc = (rostro3D[78][1] + rostro3D[108][1]) / 2.0f + (d70y + d7374y) / 2.0f;
	grafo[78].y  = yc + apertura / 2.0f;
	grafo[108].y = yc - apertura / 2.0f;

	calcular_normales_vertice();
}


void specialKeys(int key, int x, int y)
{
	// La flecha derecha incrementa su rotación en 5 grados
    if (key == GLUT_KEY_RIGHT)
        rot_y += 5;
    // La flecha izquierda disminuye su rotación en 5 grados
    else if (key == GLUT_KEY_LEFT)
        rot_y -= 5;
    else if (key == GLUT_KEY_UP)
        rot_x += 5;
    else if (key == GLUT_KEY_DOWN)
        rot_x -= 5;
    else if (key == GLUT_KEY_F1)
        rot_z += 5;
    else if (key == GLUT_KEY_F2)
        rot_z -= 5;
    glutPostRedisplay();
}

//Camara en perspectiva
void reshape(int width, int height)
{
	if (height == 0) height = 1;

	glViewport(0, 0, (GLsizei)width, (GLsizei)height);

	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();

	float aspect = (float)width/(float)height;
	gluPerspective(45.0f, aspect, 1.0f, 20.0f);   // fov, aspecto, near, far

	glMatrixMode(GL_MODELVIEW);
}

void dibujar_region(int reg) {

    // la textura solo se aplica a la piel y en modo solido
    if (reg == R_PIEL && !modo_alambre) {

        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, tex_rostro3D_id);

    } else {

        glDisable(GL_TEXTURE_2D);
    }

    glColor3fv(colores[reg]);

    glBegin(GL_TRIANGLES);

    for (int i = 0; i < TOTAL_TRIANGULOS && i < MAX_TRI; i++) {

        if (region_tri[i] != reg)
            continue;

        Vertice *v[3] = { &grafo[tri[i][0]], &grafo[tri[i][1]], &grafo[tri[i][2]] };

        // normal de la cara (producto cruz), usada en modo facetado
        float n[3];
        calcular_normal_triangulo(*v[0], *v[1], *v[2], n);

        for (int k = 0; k < 3; k++) {
            if (sombreado_suave)
                glNormal3f(v[k]->nx, v[k]->ny, v[k]->nz);
            else
                glNormal3fv(n);

            glTexCoord2f(v[k]->u, v[k]->v);          // (u,v) antes del vertice
            glVertex3f(v[k]->x, v[k]->y, v[k]->z);
        }
    }

    glEnd();

    glDisable(GL_TEXTURE_2D);
}

static const int ojo_izq[] = {27,28,29,30,31,79};
static const int ojo_der[] = {32,33,34,35,36,80};


/*En esta función me apoye de la IA, ya que no sabia exactamente cual sería una mejor alternativa para los ojos de botones, incluso para hacer un circulo perfecto
por lo que me apoye de claude, el cual me sugerio que fuera de manera matematica, ya en esto me explico que debía ser de forma matematica usando ecuación parametrica
para calcular las coordenandasda de cada punto en el borde, hazta completar 360 grados, y así dividir en triangulos consecutivos y lograr rellenar el disco, el for va del 0 hasta el 40, un aporximado, donde en cad iteración se calculan nuevos angulos donde se dibujarán los triangulos y luego rellenarlos */
void disco(float cx, float cy, float cz, float r){
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, 0, 1);
    glVertex3f(cx, cy, cz);
    for (int k = 0; k <= 40; k++){
        float a = 2.0f * 3.14159265f * k / 40;
        glVertex3f(cx + r*cosf(a), cy + r*sinf(a), cz);
    }
    glEnd();
}

void dibujar_ojo(const int *ojo, int n){
    float cx = 0, cy = 0, cz = 0;
    for (int k = 0; k < n; k++){
        cx += grafo[ojo[k]].x;
        cy += grafo[ojo[k]].y;
        cz += grafo[ojo[k]].z;
    }
    cx /= n; cy /= n; cz /= n;

    float r_ojo = 0.14f;   // tamaño del círculo (botones)
    // colores (R, G, B de 0.0 a 1.0)
    float c_ojo[3] = {0.0f, 0.0f, 0.0f};

    glDisable(GL_TEXTURE_2D);
    glColor3fv(c_ojo);

    // Grosor del ojo
    float grosor = 0.014f;
    int capas = 6;

    for (int i = 0; i < capas; i++) {
        float z = cz + 0.0579f + (grosor * i / (capas - 1));
        disco(cx, cy, z, r_ojo);
    }

    //  LÍNEAS SUELTAS (hilos de botones en ojo)
    glDisable(GL_LIGHTING);
    glLineWidth(4.0f);
    glColor3f(0.031f, 0.031f, 0.031f);//color de las lineas de los ojos
    float zl = cz + 0.080f; // posición, más adelante que los discos

    glBegin(GL_LINES);
    // diagonal 1
    glVertex3f(cx - r_ojo*0.36f, cy - r_ojo*0.36f, zl);
    glVertex3f(cx + r_ojo*0.36f, cy + r_ojo*0.36f, zl);
    // diagonal 2
    glVertex3f(cx - r_ojo*0.36f, cy + r_ojo*0.36f, zl);
    glVertex3f(cx + r_ojo*0.36f, cy - r_ojo*0.36f, zl);
    glEnd();

    glEnable(GL_DEPTH_TEST);
    glLineWidth(1.0f);
    glEnable(GL_LIGHTING);
}

//no me gustaba que se moviera con el mouse, entonces agregue una función para desactivarlo, me siento más comoda con las teclas
void activar_mouse()
{
    control_mouse = !control_mouse;
}

/* Normalizacion: regresa posicion, rotacion y escala a sus valores iniciales */
void normalizar_transformaciones(void)
{
    rot_x = rot_y = rot_z = ROT_INI;
    tras_x = TRAS_X_INI;
    tras_y = TRAS_Y_INI;
    tras_z = TRAS_Z_INI;
    scale  = SCALE_INI;
    mouse_phi = 0.0f;
    mouse_theta = 0.0f;
}

void display(void) {

    // Se limpia el color y el Z-Buffer en cada cuadro
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    //alambre
    glPolygonMode(GL_FRONT_AND_BACK, modo_alambre ? GL_LINE : GL_FILL);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    GLfloat current_diffuse[4] = {
        base_diffuse[0] * light_intensity,
        base_diffuse[1] * light_intensity,
        base_diffuse[2] * light_intensity,
        base_diffuse[3]
    };

    GLfloat current_specular[4] = {
        base_specular[0] * light_intensity,
        base_specular[1] * light_intensity,
        base_specular[2] * light_intensity,
        base_specular[3]
    };

    // Posición e intensidad de la luz
    glLightfv(GL_LIGHT0, GL_DIFFUSE, current_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, current_specular);
    glLightfv(GL_LIGHT0, GL_POSITION, light_position);

    // Transformaciones del rostro (composicion en GL_MODELVIEW)
    glTranslatef(tras_x, tras_y, tras_z);

    glRotatef(rot_x, 1, 0, 0);
    glRotatef(rot_y, 0, 1, 0);
    glRotatef(rot_z, 0, 0, 1);

    glRotatef(mouse_theta * 0.25f, 1, 0, 0);
    glRotatef(mouse_phi * 0.25f, 0, 1, 0);

    glScalef(scale, scale, scale);

    // Dibujar rostro iluminado
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    for (int i = 0; i < TOTAL_REGIONES; i++) {

        dibujar_region(i);
    }

    // Dibujar ojos
    dibujar_ojo(ojo_izq, 6);
    dibujar_ojo(ojo_der, 6);

    // Dibujar puntos sin iluminación
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    glColor3f(0.0f, 0.0f, 0.0f);

    glPointSize(2.0f);

    glBegin(GL_POINTS);

    for (int i = 0; i < TOTAL_NODOS; i++) {

        glVertex3f(
            grafo[i].x,
            grafo[i].y,
            grafo[i].z + 0.004f
        );
    }

    glEnd();

    // Lunar
    glPointSize(7.0f);

    glBegin(GL_POINTS);
        glVertex3f(0.140f, -0.427f, 0.344f);
    glEnd();
    glEnable(GL_LIGHTING);
    glutSwapBuffers();
}

void teclado(unsigned char key, int x, int y){
    switch (key){
        case '1': opActual = SERIO;   extresiones(opActual); break;
        case '2': opActual = FELIZ;   extresiones(opActual); break;
        case '3': opActual = ENOJADO; extresiones(opActual); break;
        case '4': opActual = TRISTE;  extresiones(opActual); break;

        // escalado progresivo
        case 'w': scale *= 1.1f; if (scale > SCALE_MAX) scale = SCALE_MAX; break; //agranda
        case 's': scale /= 1.1f; if (scale < SCALE_MIN) scale = SCALE_MIN; break; //reduce
        case 'd': tras_x += 0.1f; break; //mueve der
        case 'a': tras_x -= 0.1f; break; // mueve izq
        case 'y': tras_y += 0.1f; break; // sube
        case 'h': tras_y -= 0.1f; break; //baja
        case 'z': tras_z += 0.1f; break; //acerca
        case 'x': tras_z -= 0.1f; break; //aleja

        case 'n': normalizar_transformaciones(); break; //restablece todo
        case 'g': sombreado_suave = !sombreado_suave; break; //suave / facetado
        case 'f': modo_alambre = !modo_alambre; break; 
        case 'm': activar_mouse(); break; //desactivar el movimiento con el mouse
        case 'q': case 'Q': case 27: exit(0); break;
        default: return;
    }
    glutPostRedisplay();
}

int main(int argc, char **argv)
{
    clasificar_triangulos();
    construir_grafo();
    orientar_triangulos();      // normales hacia afuera
    extresiones(SERIO);         // tambien calcula las normales por vertice
    imprimir_nombres();

    printf("Teclas\n" " 1) Serio   2) Feliz   3) Enojado   4) Triste\n");
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(600, 600);
    glutInitWindowPosition(200, 200);
    glutCreateWindow("rostro3D fase 2");
    glutMotionFunc(observer_motion);
    glutPassiveMotionFunc(observer_motion);
    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(teclado);
    glutSpecialFunc(specialKeys);
    glutMainLoop();
    return 0;
}