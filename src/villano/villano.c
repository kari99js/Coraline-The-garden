#include "villano.h"
#include "raymath.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define TOTAL_NODOS 111
#define TEX_WIDTH 128
#define TEX_HEIGHT 128
#define PI 3.14159265358979323846f

enum { R_PIEL = 0, R_CEJA, R_OJO, R_LABIO, R_DIENTES };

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
    {19,15,20},{15,20,16},{21,20,16},  {17,22,18},{18,22,23},{23,18,24},
    // cierre de la malla
    {81,82,83}, {81,83,84}, {81,84,85}, {81,85,86}, {81,86,87}, {81,87,88}, {81,88,89}, {81,89,90}, {81,90,91}, {81,91,92}, {81,92,93}, {81,93,94}, {81,94,95}, {81,95,96}, {81,96,97}, {81,97,98}, {81,98,99}, {81,99,100}
};
static const int set_ceja[]    = {19,15,20,16,21,17,22,18,23,24};
static const int set_ojo[]     = {27,28,29,30,31,32,33,34,35,36,79,80};
static const int set_labio[]   = {68,69,70,71,72,73,74,78,103,102,108};
static const int set_dientes[] = {71,72,78,108};

static int contarEnTriangulo(const int t[3], const int *lista, int n) {
    int cuenta = 0;
    for (int k = 0; k < 3; k++) for (int j = 0; j < n; j++) if (t[k] == lista[j]) { cuenta++; break; }
    return cuenta;
}

static int clasificarTriangulo(const int t[3]) {
    if (contarEnTriangulo(t, set_dientes, sizeof(set_dientes)/sizeof(set_dientes[0])) == 3) return R_DIENTES;
    if (contarEnTriangulo(t, set_ojo, sizeof(set_ojo)/sizeof(set_ojo[0])) == 3) return R_OJO;
    if (contarEnTriangulo(t, set_labio, sizeof(set_labio)/sizeof(set_labio[0])) == 3) return R_LABIO;
    if (contarEnTriangulo(t, set_ceja, sizeof(set_ceja)/sizeof(set_ceja[0])) == 3) return R_CEJA;
    return R_PIEL;
}

static unsigned char limitar255(float v) { if (v < 0) return 0; if (v > 255) return 255; return (unsigned char)v; }

static Texture2D CrearTexturaRostro(void) {
    Image imagen = GenImageColor(TEX_WIDTH, TEX_HEIGHT, WHITE);
    Color *pixeles = (Color *)imagen.data;
    for (int i = 0; i < TEX_HEIGHT; i++) for (int j = 0; j < TEX_WIDTH; j++) {
        float u = (float)j/(TEX_WIDTH-1), v = (float)i/(TEX_HEIGHT-1);
        float r=238, g=224, b=216;
        int ruido = ((i*131 + j*71) ^ (i*j)) % 7 - 3; r+=ruido; g+=ruido; b+=ruido;
        float dI=(u-.25f)*(u-.25f)+(v-.40f)*(v-.40f);
        float dD=(u-.75f)*(u-.75f)+(v-.40f)*(v-.40f);
        float rub=expf(-dI/.010f)+expf(-dD/.010f); r+=8*rub; g-=22*rub; b-=18*rub;
        float eI=(u-.35f)*(u-.35f)+(v-.575f)*(v-.575f);
        float eD=(u-.65f)*(u-.65f)+(v-.575f)*(v-.575f);
        float som=expf(-eI/.006f)+expf(-eD/.006f); r-=45*som; g-=40*som; b-=25*som;
        pixeles[i*TEX_WIDTH+j]=(Color){limitar255(r),limitar255(g),limitar255(b),255};
    }
    Texture2D textura = LoadTextureFromImage(imagen);
    UnloadImage(imagen);
    SetTextureFilter(textura, TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(textura, TEXTURE_WRAP_CLAMP);
    return textura;
}

static void AplicarExpresion(Vector3 p[TOTAL_NODOS], ExpresionVillano op) {
    switch (op) {
    case VILLANO_FELIZ:
        p[70].y+=.04f; p[71].x-=.05f; p[71].y+=.09f; p[72].x+=.05f; p[72].y+=.09f;
        p[68].x-=.01f; p[68].y+=.04f; p[69].x+=.01f; p[69].y+=.04f;
        p[73].x-=.02f; p[73].y+=.03f; p[74].x+=.02f; p[74].y+=.03f;
        p[75].y+=.04f; p[77].y+=.04f; p[76].y+=.03f;
        p[66].x-=.02f; p[66].y+=.06f; p[67].x+=.02f; p[67].y+=.06f;
        p[64].y+=.05f; p[65].y+=.05f; p[62].y+=.03f; p[63].y+=.03f; p[61].y+=.02f;
        p[31].y+=.03f; p[36].y+=.03f; p[27].y+=.015f; p[35].y+=.015f; p[79].y+=.03f; p[80].y+=.03f;
        p[15].y+=.02f; p[16].y+=.02f; p[17].y+=.02f; p[18].y+=.02f; p[7].y+=.015f; p[8].y+=.015f; p[14].y+=.02f;
        p[45].x-=.01f; p[46].x+=.01f; break;
    case VILLANO_ENOJADO:
        p[16].x+=.03f; p[16].y-=.07f; p[17].x-=.03f; p[17].y-=.07f; p[14].y-=.04f; p[15].y-=.03f; p[18].y-=.03f; p[7].y-=.005f; p[8].y-=.005f;
        p[12].y-=.02f; p[13].y-=.02f; p[25].y-=.02f; p[21].y-=.03f; p[22].y-=.03f; p[20].y-=.02f; p[23].y-=.02f;
        p[29].y-=.03f; p[33].y-=.03f; p[28].y-=.02f; p[34].y-=.02f; p[45].x-=.015f; p[45].y+=.01f; p[46].x+=.015f; p[46].y+=.01f;
        p[71].x+=.02f; p[71].y-=.03f; p[72].x-=.02f; p[72].y-=.03f; p[68].y-=.02f; p[69].y-=.02f; p[70].y-=.015f;
        p[73].y+=.02f; p[74].y+=.02f; p[76].y+=.02f; p[75].y+=.015f; p[77].y+=.015f; break;
    case VILLANO_TRISTE:
        p[71].x+=.01f; p[71].y-=.07f; p[72].x-=.01f; p[72].y-=.07f; p[68].y-=.02f; p[69].y-=.02f; p[70].y-=.01f;
        p[75].y+=.03f; p[77].y+=.03f; p[76].y+=.03f; p[66].y-=.03f; p[67].y-=.03f;
        p[16].x+=.01f; p[16].y+=.06f; p[17].x-=.01f; p[17].y+=.06f; p[14].y+=.05f; p[15].y+=.01f; p[18].y+=.01f;
        p[7].y-=.02f; p[8].y-=.02f; p[12].y+=.03f; p[13].y+=.03f; p[28].y-=.02f; p[34].y-=.02f; p[29].y-=.025f; p[33].y-=.025f; p[27].y-=.01f; p[35].y-=.01f; break;
    default: break;
    }
    float d70y=p[70].y-rostro3D[70][1], d68x=p[68].x-rostro3D[68][0], d68y=p[68].y-rostro3D[68][1], d69x=p[69].x-rostro3D[69][0], d69y=p[69].y-rostro3D[69][1];
    float d7374y=((p[73].y-rostro3D[73][1])+(p[74].y-rostro3D[74][1]))/2.0f;
    p[101].x+=.5f*(p[70].x-rostro3D[70][0]); p[101].y+=.5f*d70y;
    p[105].x+=.6f*d68x; p[105].y+=.6f*d68y; p[106].x+=.6f*d69x; p[106].y+=.6f*d69y;
    p[107].x+=.6f*(p[70].x-rostro3D[70][0]); p[107].y+=.6f*d70y; p[102].x+=p[70].x-rostro3D[70][0]; p[102].y+=d70y; p[103].y+=d7374y;
    p[109].x+=.5f*d68x; p[109].y+=.5f*d68y; p[110].x+=.5f*d69x; p[110].y+=.5f*d69y;
    float apertura=(op==VILLANO_FELIZ)? .045f : ((op==VILLANO_SERIO)? .028f : 0.0f);
    float yc=(rostro3D[78][1]+rostro3D[108][1])/2.0f+(d70y+d7374y)/2.0f;
    p[78].y=yc+apertura/2.0f; p[108].y=yc-apertura/2.0f;
}

static void Normalizar(Vector3 *n) { float l=sqrtf(n->x*n->x+n->y*n->y+n->z*n->z); if(l>1e-6f){n->x/=l;n->y/=l;n->z/=l;} else *n=(Vector3){0,0,1}; }

static void AgregarVertice(Mesh *m, int idx, Vector3 p, Vector3 n, Color color) {
    int k=idx; m->vertices[k*3]=p.x; m->vertices[k*3+1]=p.y; m->vertices[k*3+2]=p.z;
    m->normals[k*3]=n.x; m->normals[k*3+1]=n.y; m->normals[k*3+2]=n.z;
    m->texcoords[k*2]=(p.x+1.0f)/2.0f; m->texcoords[k*2+1]=(p.y+1.0f)/2.0f;
    m->colors[k*4]=color.r; m->colors[k*4+1]=color.g; m->colors[k*4+2]=color.b; m->colors[k*4+3]=255;
    m->indices[k]=(unsigned short)k;
}

/* ===================== ARAÑA: patas y abdomen =====================
   Todo se genera por código y se agrega a la MISMA malla del rostro,
   así que gira, escala y se dibuja igual que antes (DibujarVillano no cambia).
   El rostro es el "cefalotórax": las patas salen de los lados de la cabeza
   y el abdomen cuelga hacia atrás (-Z).                                     */
#define PATAS_POR_LADO   4      // 4 por lado = 8 patas
#define LADOS_TUBO       8      // caras de cada segmento de pata
#define ANILLOS_ELIP    14      // resolución del abdomen
#define SEG_ELIP        20
#define ANILLOS_ART      6      // resolución de las articulaciones
#define SEG_ART          8
#define VERTS_ELIP(a,s)  ((a)*(s)*6)
#define VERTS_PATA       (3*LADOS_TUBO*6 + 3*VERTS_ELIP(ANILLOS_ART,SEG_ART))
#define VERTS_ARANA      (VERTS_ELIP(ANILLOS_ELIP,SEG_ELIP) + 2*PATAS_POR_LADO*VERTS_PATA)

static Color MezclarColor(Color a, Color b, float t) {
    return (Color){ (unsigned char)(a.r+(b.r-a.r)*t), (unsigned char)(a.g+(b.g-a.g)*t),
                    (unsigned char)(a.b+(b.b-a.b)*t), 255 };
}

// Sombreado falso por vértice (el shader por defecto de raylib no usa luces).
static Color ColorArana(Vector3 n, Color base, float marca) {
    float d = n.x*.30f + n.y*.70f + n.z*.65f; if (d < 0) d = 0;
    float s = .45f + .55f*d;
    Color c = MezclarColor(base, (Color){200,20,30,255}, marca);   // marca roja tipo viuda negra
    return (Color){ (unsigned char)(c.r*s), (unsigned char)(c.g*s), (unsigned char)(c.b*s), 255 };
}

// Agrega un triángulo asegurando que quede mirando hacia afuera (backface culling).
static void AgregarTriOrientado(Mesh *m, int *cursor, Vector3 p[3], Vector3 n[3], Color c[3]) {
    Vector3 g = Vector3CrossProduct(Vector3Subtract(p[1],p[0]), Vector3Subtract(p[2],p[0]));
    Vector3 fuera = Vector3Add(Vector3Add(n[0],n[1]),n[2]);
    if (Vector3DotProduct(g, fuera) < 0) {
        Vector3 tp=p[1]; p[1]=p[2]; p[2]=tp;
        Vector3 tn=n[1]; n[1]=n[2]; n[2]=tn;
        Color   tc=c[1]; c[1]=c[2]; c[2]=tc;
    }
    for (int k = 0; k < 3; k++) AgregarVertice(m, (*cursor)++, p[k], n[k], c[k]);
}

// Elipsoide (abdomen y articulaciones).
static void AgregarElipsoide(Mesh *m, int *cursor, Vector3 c, Vector3 r, int anillos, int seg, Color base, int conMarca) {
    for (int i = 0; i < anillos; i++) for (int j = 0; j < seg; j++) {
        Vector3 P[4], N[4]; Color C[4];
        for (int q = 0; q < 4; q++) {
            int ii = i + (q >= 2), jj = j + (q == 1 || q == 2);
            float th = PI*ii/anillos, ph = 2*PI*jj/seg;
            Vector3 d = { sinf(th)*cosf(ph), cosf(th), sinf(th)*sinf(ph) };
            P[q] = (Vector3){ c.x+r.x*d.x, c.y+r.y*d.y, c.z+r.z*d.z };
            N[q] = (Vector3){ d.x/r.x, d.y/r.y, d.z/r.z }; Normalizar(&N[q]);
            float marca = 0;
            if (conMarca) { float dd = N[q].y*.75f - N[q].z*.65f; marca = fminf(fmaxf((dd-.80f)/.15f, 0.0f), 1.0f); }
            C[q] = ColorArana(N[q], base, marca);
        }
        Vector3 pa[3]={P[0],P[1],P[2]}, na[3]={N[0],N[1],N[2]}; Color ca[3]={C[0],C[1],C[2]};
        Vector3 pb[3]={P[0],P[2],P[3]}, nb[3]={N[0],N[2],N[3]}; Color cb[3]={C[0],C[2],C[3]};
        AgregarTriOrientado(m, cursor, pa, na, ca);
        AgregarTriOrientado(m, cursor, pb, nb, cb);
    }
}

// Segmento de pata: cilindro cónico de A (radio ra) a B (radio rb).
static void AgregarTubo(Mesh *m, int *cursor, Vector3 a, Vector3 b, float ra, float rb, Color base) {
    Vector3 eje = Vector3Normalize(Vector3Subtract(b, a));
    Vector3 aux = (fabsf(eje.y) > .9f) ? (Vector3){1,0,0} : (Vector3){0,1,0};
    Vector3 u = Vector3Normalize(Vector3CrossProduct(eje, aux)), w = Vector3CrossProduct(eje, u);
    for (int k = 0; k < LADOS_TUBO; k++) {
        Vector3 P[4], N[4]; Color C[4];
        for (int q = 0; q < 4; q++) {
            int kk = k + (q == 1 || q == 2);
            float ang = 2*PI*kk/LADOS_TUBO;
            N[q] = Vector3Add(Vector3Scale(u, cosf(ang)), Vector3Scale(w, sinf(ang)));
            P[q] = Vector3Add((q < 2) ? a : b, Vector3Scale(N[q], (q < 2) ? ra : rb));
            C[q] = ColorArana(N[q], base, 0);
        }
        Vector3 pa[3]={P[0],P[1],P[2]}, na[3]={N[0],N[1],N[2]}; Color ca[3]={C[0],C[1],C[2]};
        Vector3 pb[3]={P[0],P[2],P[3]}, nb[3]={N[0],N[2],N[3]}; Color cb[3]={C[0],C[2],C[3]};
        AgregarTriOrientado(m, cursor, pa, na, ca);
        AgregarTriOrientado(m, cursor, pb, nb, cb);
    }
}

// Una pata: hombro -> rodilla (sube y sale) -> codo (baja) -> pie (toca el "suelo").
static void AgregarPata(Mesh *m, int *cursor, float lado, int idx) {
    const Color base = {55, 45, 62, 255};
    float t  = (PATAS_POR_LADO > 1) ? (float)idx/(PATAS_POR_LADO-1) : 0.5f;
    float az = (50.0f - 110.0f*t) * PI/180.0f;       // 1ª pata hacia adelante ... última hacia atrás
    float L  = .95f + .20f*sinf(PI*t);               // las del medio son más largas
    Vector3 d = { lado*cosf(az), 0.0f, sinf(az) };   // dirección horizontal de la pata
    Vector3 P0 = { lado*.62f, 0.0f, -.10f*t };       // nace en el costado de la cabeza
    Vector3 P1 = { P0.x+d.x*.45f*L, P0.y+.75f*L, P0.z+d.z*.45f*L };   // rodilla (punto más alto)
    Vector3 P2 = { P0.x+d.x*.95f*L, P0.y+.30f*L, P0.z+d.z*.95f*L };
    Vector3 P3 = { P0.x+d.x*1.25f*L, -1.0f,      P0.z+d.z*1.25f*L };   // pie
    AgregarTubo(m, cursor, P0, P1, .060f, .050f, base);
    AgregarTubo(m, cursor, P1, P2, .050f, .038f, base);
    AgregarTubo(m, cursor, P2, P3, .038f, .012f, base);
    AgregarElipsoide(m, cursor, P0, (Vector3){.060f,.060f,.060f}, ANILLOS_ART, SEG_ART, base, 0);
    AgregarElipsoide(m, cursor, P1, (Vector3){.050f,.050f,.050f}, ANILLOS_ART, SEG_ART, base, 0);
    AgregarElipsoide(m, cursor, P2, (Vector3){.038f,.038f,.038f}, ANILLOS_ART, SEG_ART, base, 0);
}

static void AgregarArana(Mesh *m, int *cursor) {
    // Abdomen detrás de la cabeza (tapa también la parte abierta de atrás del rostro).
    AgregarElipsoide(m, cursor, (Vector3){0.0f, -.15f, -.95f}, (Vector3){.72f, .66f, .85f},
                     ANILLOS_ELIP, SEG_ELIP, (Color){45,35,55,255}, 1);
    for (int i = 0; i < PATAS_POR_LADO; i++) { AgregarPata(m, cursor, -1.0f, i); AgregarPata(m, cursor, +1.0f, i); }
}

static Model CrearModeloRostro(const Vector3 puntos[TOTAL_NODOS], Texture2D textura) {
    const int nTri=(int)(sizeof(triangulos)/sizeof(triangulos[0]));
    const int vertices=nTri*3 + 2*40*3 + 2*4*6 + VERTS_ARANA;
    Mesh m={0}; m.vertexCount=vertices; m.triangleCount=vertices/3;
    m.vertices=MemAlloc(vertices*3*sizeof(float)); m.normals=MemAlloc(vertices*3*sizeof(float));
    m.texcoords=MemAlloc(vertices*2*sizeof(float)); m.colors=MemAlloc(vertices*4*sizeof(unsigned char)); m.indices=MemAlloc(vertices* sizeof(unsigned short));
    Vector3 normales[TOTAL_NODOS]={0};
    int orden[nTri][3];
    for(int i=0;i<nTri;i++){
        int a=triangulos[i][0],b=triangulos[i][1],c=triangulos[i][2];
        Vector3 ab=Vector3Subtract(puntos[b],puntos[a]), ac=Vector3Subtract(puntos[c],puntos[a]);
        Vector3 n=Vector3CrossProduct(ab,ac);
        Vector3 centro={(puntos[a].x+puntos[b].x+puntos[c].x)/3.0f,(puntos[a].y+puntos[b].y+puntos[c].y)/3.0f,(puntos[a].z+puntos[b].z+puntos[c].z)/3.0f};
        Vector3 hacia=Vector3Subtract(centro,(Vector3){0.0f,0.0f,-0.25f});
        if(Vector3DotProduct(n,hacia)<0){int tmp=b;b=c;c=tmp;}
        orden[i][0]=a;orden[i][1]=b;orden[i][2]=c;
        Vector3 nn=Vector3CrossProduct(Vector3Subtract(puntos[b],puntos[a]),Vector3Subtract(puntos[c],puntos[a])); Normalizar(&nn);
        normales[a]=Vector3Add(normales[a],nn); normales[b]=Vector3Add(normales[b],nn); normales[c]=Vector3Add(normales[c],nn);
    }
    for(int i=0;i<TOTAL_NODOS;i++) Normalizar(&normales[i]);
    int cursor=0;
    for(int i=0;i<nTri;i++){
        int reg=clasificarTriangulo(triangulos[i]);
        Color color=WHITE;
        if(reg==R_CEJA || reg==R_LABIO) color=BLACK;
        else if(reg==R_OJO) color=(Color){242,242,242,255};
        else if(reg==R_DIENTES) color=WHITE;
        for(int k=0;k<3;k++){int id=orden[i][k]; AgregarVertice(&m,cursor++,puntos[id],normales[id],color);}
    }
    // Botones negros sobre los ojos: discos triangulados orientados hacia +Z.
    const int ojos[2][6]={{27,28,29,30,31,79},{32,33,34,35,36,80}};
    for(int o=0;o<2;o++){Vector3 c={0}; for(int k=0;k<6;k++) c=Vector3Add(c,puntos[ojos[o][k]]); c=Vector3Scale(c,1.0f/6.0f); c.z+=.065f;
        for(int k=0;k<40;k++){float a0=2*PI*k/40, a1=2*PI*(k+1)/40; Vector3 p0={c.x+.14f*cosf(a0),c.y+.14f*sinf(a0),c.z}, p1={c.x+.14f*cosf(a1),c.y+.14f*sinf(a1),c.z}; Vector3 n={0,0,1};
            AgregarVertice(&m,cursor++,c,n,BLACK); AgregarVertice(&m,cursor++,p0,n,BLACK); AgregarVertice(&m,cursor++,p1,n,BLACK);}
        // Las cuatro puntadas se representan como pequeños rectángulos oscuros.
        for(int line=0;line<2;line++){float dx=.050f,dy=.050f; Vector3 a={c.x-dx,c.y-dy,c.z+.003f}, b={c.x+dx,c.y+dy,c.z+.003f}; if(line==1){a.y=c.y+dy;b.y=c.y-dy;}
            Vector3 perp={-(b.y-a.y)*.055f,(b.x-a.x)*.055f,0}; Vector3 q0=Vector3Add(a,perp),q1=Vector3Add(b,perp),q2=Vector3Subtract(b,perp),q3=Vector3Subtract(a,perp); Vector3 n={0,0,1};
            AgregarVertice(&m,cursor++,q0,n,(Color){35,35,35,255}); AgregarVertice(&m,cursor++,q1,n,(Color){35,35,35,255}); AgregarVertice(&m,cursor++,q2,n,(Color){35,35,35,255});
            AgregarVertice(&m,cursor++,q0,n,(Color){35,35,35,255}); AgregarVertice(&m,cursor++,q2,n,(Color){35,35,35,255}); AgregarVertice(&m,cursor++,q3,n,(Color){35,35,35,255});
        }
    }
    AgregarArana(&m,&cursor);   // patas de araña + abdomen
    UploadMesh(&m,false); Model modelo=LoadModelFromMesh(m); modelo.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture=textura; return modelo;
}

static Vector3 actuales[TOTAL_NODOS];   // forma que se ve en este momento

static void PuntosDeExpresion(Vector3 p[TOTAL_NODOS], ExpresionVillano e) {
    for (int i = 0; i < TOTAL_NODOS; i++) p[i] = (Vector3){ rostro3D[i][0], rostro3D[i][1], rostro3D[i][2] };
    AplicarExpresion(p, e);
}
bool InicializarVillano(Villano *v) {
    if (!v) return false;
    memset(v, 0, sizeof(*v));
    v->textura = CrearTexturaRostro();
    if (v->textura.id == 0) return false;
    PuntosDeExpresion(actuales, VILLANO_SERIO);
    v->modelo = CrearModeloRostro(actuales, v->textura);
    v->cargado = true;
    return true;
}
// Solo fija la expresión destino; ActualizarVillano hace la transición
void CambiarExpresionVillano(Villano *v, ExpresionVillano e) {
    if (v && v->cargado) v->expresion = e;
}
void ActualizarVillano(Villano *v, float dt) {
    if (!v || !v->cargado) return;
    Vector3 destino[TOTAL_NODOS];
    PuntosDeExpresion(destino, v->expresion);
    float t = fminf(dt * 8.0f, 1.0f), mayor = 0.0f;
    for (int i = 0; i < TOTAL_NODOS; i++) {
        float d = Vector3Distance(actuales[i], destino[i]);
        if (d > mayor) mayor = d;
    }
    if (mayor < 0.0005f) return;          // ya llegó: no recalcular
    for (int i = 0; i < TOTAL_NODOS; i++) actuales[i] = Vector3Lerp(actuales[i], destino[i], t);

    // Recalcula vértices y normales, y actualiza los buffers (conserva el shader)
    Model nuevo = CrearModeloRostro(actuales, v->textura);
    Mesh n = nuevo.meshes[0], m = v->modelo.meshes[0];
    UpdateMeshBuffer(m, 0, n.vertices, n.vertexCount * 3 * sizeof(float), 0);
    UpdateMeshBuffer(m, 1, n.texcoords, n.vertexCount * 2 * sizeof(float), 0);
    UpdateMeshBuffer(m, 2, n.normals, n.vertexCount * 3 * sizeof(float), 0);
    UpdateMeshBuffer(m, 3, n.colors, n.vertexCount * 4, 0);
    UnloadModel(nuevo);
}
void DibujarGrafoVillano(Vector3 pos, float escala) {
    static bool ady[TOTAL_NODOS][TOTAL_NODOS];
    int nTri = (int)(sizeof(triangulos) / sizeof(triangulos[0]));
    for (int i = 0; i < nTri; i++)
        for (int k = 0; k < 3; k++) {
            int a = triangulos[i][k], b = triangulos[i][(k + 1) % 3];
            ady[a][b] = ady[b][a] = true;
        }
    for (int a = 0; a < TOTAL_NODOS; a++)
        for (int b = a + 1; b < TOTAL_NODOS; b++)
            if (ady[a][b]) DrawLine3D(Vector3Add(pos, Vector3Scale(actuales[a], escala)),
                                      Vector3Add(pos, Vector3Scale(actuales[b], escala)), LIME);
}
void DibujarVillano(Villano *v, Vector3 posicion, float escala, float rotacionY) {
    if(!v || !v->cargado) return; DrawModelEx(v->modelo,posicion,(Vector3){0,1,0},rotacionY,(Vector3){escala,escala,escala},WHITE);
}

void DescargarVillano(Villano *v) { if(!v || !v->cargado) return;
    // La textura se libera por separado porque también se conserva en Villano.textura.
    v->modelo.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture=(Texture2D){0};
    UnloadModel(v->modelo); UnloadTexture(v->textura); v->cargado=false; }