#include "raylib.h"
#include <stdio.h>
#include "raymath.h"
#include <math.h>
#include "rlgl.h"
#include "estructuras.h"
#include "villano/villano.h"

#define GLSL_VERSION 330
#define MAX_LLAVES 3
#define MAX_PROYECTILES 24
#define MAX_PARTICULAS 300      
#define MAX_LUCIERNAGAS 40      
#define MAX_ARBOLES 20         
#define NUM_LUCES 4            
#define PARTICULAS_POR_IMPACTO 18


// Proyectiles que utilizan Coraline y el villano durante el combate

typedef struct {
    Vector3 posicion;
    Vector3 direccion;
    float velocidad;
    float radio;
    int danio;
    bool activo;
    bool esVillano;
    Color color;
} Proyectil;


// Partículas que aparecen cuando una esfera golpea a un personaje
typedef struct {
    Vector3 posicion;
    Vector3 velocidad;
    float vida;
    float vidaMaxima;
    float radio;
    Color color;
    bool activa;
} Particula;

// Crea partículas en el lugar donde ocurre un impacto
void CrearParticulasImpacto(Particula particulas[], Vector3 origen, Color color)
{
    for (int n = 0; n < PARTICULAS_POR_IMPACTO; n++)
    {
        for (int i = 0; i < MAX_PARTICULAS; i++)
        {
            if (!particulas[i].activa)
            {
                // Se genera una dirección diferente para cada partícula
                Vector3 direccion = {
                    (float)GetRandomValue(-100, 100) / 100.0f,
                    (float)GetRandomValue(-30, 100) / 100.0f,
                    (float)GetRandomValue(-100, 100) / 100.0f
                };
                if (Vector3Length(direccion) < 0.01f) direccion = (Vector3){0, 1, 0};
                direccion = Vector3Normalize(direccion);

                // Cada partícula tiene una velocidad, duración y tamaño aleatorios
                float rapidez = (float)GetRandomValue(30, 65) / 10.0f;
                particulas[i].posicion = origen;
                particulas[i].velocidad = Vector3Scale(direccion, rapidez);
                particulas[i].vida = (float)GetRandomValue(35, 70) / 100.0f;
                particulas[i].vidaMaxima = particulas[i].vida;
                particulas[i].radio = (float)GetRandomValue(5, 11) / 100.0f;
                particulas[i].color = color;
                particulas[i].activa = true;
                break;
            }
        }
    }
}

// Datos de las luciérnagas que se mueven por el jardín
typedef struct {
    Vector3 base;
    float fase;
    float rapidez;
} Luciernaga;

// Crea los pequeños puntos de luz que quedan detrás de los proyectiles
static void CrearEstela(Particula particulas[], Vector3 posicion, Color color)
{
    for (int i = 0; i < MAX_PARTICULAS; i++)
    {
        if (!particulas[i].activa)
        {
            particulas[i].posicion = posicion;
            particulas[i].velocidad = (Vector3){ 0.0f, 0.0f, 0.0f };
            particulas[i].vida = 0.25f;
            particulas[i].vidaMaxima = 0.25f;
            particulas[i].radio = 0.08f;
            particulas[i].color = color;
            particulas[i].activa = true;
            break;
        }
    }
}

// Asigna los valores necesarios para crear un proyectil
static void CrearProyectil(Proyectil *p, Vector3 origen, Vector3 direccion,
        float velocidad, float radio, int danio, bool esVillano, Color color)
        {
            p->posicion = origen;
            p->direccion = direccion;
            p->velocidad = velocidad;
            p->radio = radio;
            p->danio = danio;
            p->activo = true;
            p->esVillano = esVillano;
            p->color = color;
        }

// Estados por los que puede pasar el juego
typedef enum {
    MENU,
    CINEMATICA,
    EXPLORACION,
    COMBATE,
    PAUSA,
    VICTORIA,
    DERROTA
} estadojuego;

// Información de cada llave que se puede recoger
typedef struct {
    int id;
    Model modelo;
    Vector3 posicion;
    float radioColision;
    bool recolectado;
} ObjetoRecolectable;

// Convierte la imagen panorámica en un cubemap para el cielo
static TextureCubemap GenTextureCubemap(
    Shader shader,
    Texture2D panorama,
    int size,
    int format
);

// FUNCIÓN PRINCIPAL
int main(void)
{
    //  INICIALIZACIÓN DEL JUEGO 
    Nodo *coleccionables = NULL;
    bool mostrarHistorial = false;

    // Activar el suavizado de los bordes
    SetConfigFlags(FLAG_MSAA_4X_HINT);

    InitWindow(1080, 600, "Coraline");

    // Cargar el modelo del rostro del villano
    Villano villano = {0};

    // La carpeta de recursos se encuentra junto a la carpeta bin
    ChangeDirectory(TextFormat("%s../assets", GetApplicationDirectory()));

    if (!InicializarVillano(&villano))
    {
        TraceLog(LOG_WARNING, "No se pudo cargar el rostro del villano");
    }

    // Estado inicial del juego
    estadojuego estadoActual = MENU;

    // Pila donde se guardan los estados anteriores
    Pila historialEstados;
    inicializarPila(&historialEstados);

    // Cola que almacena los eventos de la cinemática
    Cola colaCinematica;
    inicializarCola(&colaCinematica);


    // Árbol que utiliza el villano para elegir sus ataques
    NodoArbol *arbolVillano = crearNodoArbol(NODO_DECISION_DISTANCIA, 5.0f);

    if (arbolVillano != NULL)
    {
        arbolVillano->izquierda = crearNodoArbol(ACCION_ATAQUE_RAPIDO, 0.0f);

        arbolVillano->derecha =  crearNodoArbol(ACCION_ATAQUE_ALCANCE, 0.0f);
    }

    // Comprobar que se hayan creado todos los nodos
    if (arbolVillano != NULL &&
        arbolVillano->izquierda != NULL &&
        arbolVillano->derecha != NULL)
    {
        TraceLog(LOG_INFO, "ARBOL DEL VILLANO CREADO CORRECTAMENTE");
    }
    else
    {
        TraceLog(LOG_WARNING, "NO SE PUDO CREAR EL ARBOL DEL VILLANO");
    }

    int eventoActual = 0;

    // Opción seleccionada en el menú
    int opcionMenu = 0;

    // Vida y tiempos de espera de los ataques
    int vidaCoraline = 100;
    int vidaVillano = 100;
    float tiempoEntreAtaquesVillano = 2.8f;
    float tiempoInvulnerable = 0.0f;
    float tiempoExpresionAtaque = 0.0f;
    float tiempoMensajeCombate = 3.0f;
    float tiempoEntreAtaquesCoraline = 0.0f;
    bool ataqueVillanoActivo = false;
    bool ataqueCoralineActivo = false;
    float tiempoMensajeEsfera = 0.0f;   // Duración del aviso de esfera lanzada
    bool ataqueRapidoElegido = false;
    float tiempoReaccionVillano = 0.0f;
    float tiempoSacudidaVillano = 0.0f;
    Proyectil proyectiles[MAX_PROYECTILES] = { 0 };
    Particula particulas[MAX_PARTICULAS] = { 0 };

    // Efectos que se utilizan durante el juego
    float sacudidaCamara = 0.0f;                          // Movimiento de la cámara al recibir daño
    float tiempoDestello = 0.0f;                          // Duración del destello al impactar
    Vector3 posicionDestello = { 0.0f, 1.0f, 0.0f };
    Vector3 colorDestello = { 0.0f, 0.0f, 0.0f };
    bool caminando = false;                               // Indica si Coraline está caminando
    float tiempoCaminata = 0.0f;

    // Posiciones y colores de las luces que utiliza el shader
    Vector3 posicionesLuces[NUM_LUCES];
    Vector3 coloresLuces[NUM_LUCES];

    // Distribuir las luciérnagas por el jardín
    Luciernaga luciernagas[MAX_LUCIERNAGAS] = { 0 };
    for (int i = 0; i < MAX_LUCIERNAGAS; i++)
    {
        luciernagas[i].base.x = (float)GetRandomValue(-300, 300) / 10.0f;
        luciernagas[i].base.y = (float)GetRandomValue(10, 30) / 10.0f;
        luciernagas[i].base.z = (float)GetRandomValue(-300, 300) / 10.0f;
        luciernagas[i].fase = (float)GetRandomValue(0, 628) / 100.0f;
        luciernagas[i].rapidez = (float)GetRandomValue(5, 15) / 10.0f;
    }

    //  VARIABLES DE CORALINE 
    Vector3 posicioncoraline = {0.0f, 0.0f, 0.0f};
    float velocidad = 7.0f;          // Unidades que avanza por segundo
    float velocidadsalto = 0.0f;
    float gravedad = 18.0f;
    float Fsalto = 10.0f;
    float rotacioncoraline = 0.0f;
    float correccionModelo = 0.0f;   // Ajuste del ángulo según la orientación original del modelo

    int aire = 0;

    //  VARIABLES DE LA CINEMÁTICA 
    float tiempoCinematica = 0.0f;
    int escenaCinematica = 0;

    // Duración de cada una de las cinco escenas
    const float duracionEscena = 19.0f;   // 5 escenas de 19 segundos
    int modoCamara = 0;                   // C cambia entre las vistas disponibles
    bool verGrafo = false;                // M muestra u oculta la malla del rostro

    Vector3 posicionesCamara[5] = {
        { 0.0f, 9.0f, 14.0f },
        { 5.0f, 4.0f, 8.0f },
        { 0.0f, 2.5f, 5.0f },
        { 0.0f, 1.8f, 1.5f },
        { -5.0f, 4.0f, 7.0f }
    };

    Vector3 objetivosCamara[5] = {
        { 0.0f, 0.0f, 0.0f },
        { 0.0f, 1.0f, 0.0f },
        { 0.0f, 1.0f, -4.0f },
        { 0.0f, 1.0f, -4.0f },
        { 0.0f, 1.0f, 0.0f }
    };

    //  CÁMARA 
    // Valores para controlar la vista orbital
    float angulocamara = 0.0f;
    float sensibilidad = 0.003f;
    float inclinacionCamara = 0.7f;
    float distanciaCamara = 6.0f;

    // Configuración inicial de la cámara
    Camera3D camara = {0};
    camara.position = (Vector3){0.0f, 3.0f, 6.0f}; // Posición de la cámara
    camara.target = posicioncoraline; // Punto al que está mirando
    camara.up = (Vector3){0.0f, 1.0f, 0.0f}; // Eje vertical
    camara.fovy = 60.0f; // Campo de visión

    camara.projection = CAMERA_PERSPECTIVE;

    //  CARGA DE MODELOS Y TEXTURAS 
    Model modelo = LoadModel("modelos/coraline_jones.glb");
    Texture2D patio = LoadTexture("texturas/textura5.png");

    // Modelo que se utiliza para representar las llaves
    ObjetoRecolectable llaves[MAX_LLAVES];
    Model modeloLlave = LoadModel("modelos/llave.glb");

    Shader shaderIluminacion = LoadShader(
        "shaders/lighting.vs",
        "shaders/lighting.fs"
    );


    //  CONFIGURACIÓN DE LAS LUCES 

    // Luz ambiental para darle al escenario un tono nocturno
    Vector3 luzAmbiental = { 0.12f, 0.12f, 0.12f };

    // Luz que simula la iluminación de la luna
    Vector3 direccionLuz = { 0.4f, -1.0f, 0.3f };
    Vector3 colorDireccional = { 0.45f, 0.55f, 0.85f };

    // Luz violeta que ilumina la zona del villano
    Vector3 posicionLuzPuntual = { 0.0f, 3.0f, -3.5f };
    Vector3 colorPuntual = { 2.0f, 0.25f, 1.2f };

    // Enviar los valores iniciales al shader
    SetShaderValue(
        shaderIluminacion,
        GetShaderLocation(shaderIluminacion, "ambientColor"),
        &luzAmbiental,
        SHADER_UNIFORM_VEC3
    );

    SetShaderValue(
        shaderIluminacion,
        GetShaderLocation(shaderIluminacion, "lightDirection"),
        &direccionLuz,
        SHADER_UNIFORM_VEC3
    );

    SetShaderValue(
        shaderIluminacion,
        GetShaderLocation(shaderIluminacion, "lightColor"),
        &colorDireccional,
        SHADER_UNIFORM_VEC3
    );

    // Guardar las ubicaciones de las variables que se actualizan durante el juego
    int ubicacionVista = GetShaderLocation(shaderIluminacion, "viewPos");
    int ubicacionLucesPos = GetShaderLocation(shaderIluminacion, "pointLightPos[0]");
    int ubicacionLucesCol = GetShaderLocation(shaderIluminacion, "pointLightCol[0]");

    // Valores de la niebla del escenario
    Vector3 colorNiebla = { 0.05f, 0.07f, 0.13f };
    float densidadNiebla = 0.02f;

    SetShaderValue(
        shaderIluminacion,
        GetShaderLocation(shaderIluminacion, "fogColor"),
        &colorNiebla,
        SHADER_UNIFORM_VEC3
    );

    SetShaderValue(
        shaderIluminacion,
        GetShaderLocation(shaderIluminacion, "fogDensity"),
        &densidadNiebla,
        SHADER_UNIFORM_FLOAT
    );


    // Ubicación de las tres llaves dentro del jardín
    Vector3 posicionesllaves[MAX_LLAVES] = {
        { 3.0f, 0.5f, 2.0f },
        { -5.0f, 0.5f, 8.0f },
        { 10.0f, 0.5f, -6.0f }
    };

    // Asignar los datos iniciales de cada llave
    for (int i = 0; i < MAX_LLAVES; i++)
    {
        llaves[i].id = i + 1;
        llaves[i].modelo = modeloLlave;
        llaves[i].posicion = posicionesllaves[i];
        llaves[i].radioColision = 1.0f;
        llaves[i].recolectado = false;
    }

    // Mejorar cómo se ve la textura del suelo
    GenTextureMipmaps(&patio);                               // Crear versiones más pequeñas para evitar parpadeos a lo lejos
    SetTextureFilter(patio, TEXTURE_FILTER_ANISOTROPIC_16X); // Mantener la textura nítida al verla desde ciertos ángulos
    SetTextureWrap(patio, TEXTURE_WRAP_REPEAT);
    DisableCursor(); // Ocultar el cursor mientras se juega

    /*TraceLog(LOG_INFO, "Cantidad de mallas: %i", modelo.meshCount);
    TraceLog(LOG_INFO, "Cantidad de materiales: %i", modelo.materialCount);

    for (int i = 0; i < modelo.materialCount; i++)
    {
        Texture2D textura =
            modelo.materials[i].maps[MATERIAL_MAP_ALBEDO].texture;

        TraceLog(LOG_INFO,
            "Material %i | ID: %i | Ancho: %i | Alto: %i",
            i,
            textura.id,
            textura.width,
            textura.height
        );
    }*/

    //  TERRENO 
    float tamanoTerreno = 80.0f;
    Mesh plano = GenMeshPlane(tamanoTerreno, tamanoTerreno, 1, 1);

    // Ajustar cuántas veces se repite la textura en el suelo
    // Un valor mayor hace que los cuadros de la textura sean más pequeños
    float repeticiones = 20.0f;
    for (int i = 0; i < plano.vertexCount * 2; i++)
    {
        plano.texcoords[i] *= repeticiones;
    }

    // Actualizar las coordenadas de textura en la GPU para que se apliquen los cambios
    // El número 1 indica que se están actualizando las coordenadas de textura
    UpdateMeshBuffer(plano, 1, plano.texcoords, plano.vertexCount * 2 * sizeof(float), 0);

    Model terreno = LoadModelFromMesh(plano);

    // Colocar la textura del patio en el terreno
    terreno.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = patio;

    //  ÁRBOLES 
    // Los modelos se cargan una vez y después se colocan en distintas partes del mapa
    Model modeloArbol = LoadModel("modelos/arbolitomuerto.glb");
    Model modeloArbol2 = LoadModel("modelos/arbolito2.glb");

    bool arbol2Cargado = (modeloArbol2.meshCount > 0);

    // Escala general de los árboles
    float escalaBaseArbol = 1.0f;

    // Ajuste para que los árboles queden apoyados en el suelo
    float ajusteAlturaArbol = 0.0f;

    // Revisar si se pudo cargar el primer modelo
    bool arbolCargado = (modeloArbol.meshCount > 0);

    if (!arbolCargado)
    {
        TraceLog(LOG_WARNING, "No se pudo cargar el modelo del arbol");
    }

    Vector3 posicionesArboles[MAX_ARBOLES] = {
        { -14.0f, 0.0f, -12.0f }, { -22.0f, 0.0f, -3.0f },  { -18.0f, 0.0f, 10.0f },
        { -9.0f, 0.0f, 22.0f },   { 6.0f, 0.0f, 24.0f },    { 18.0f, 0.0f, 16.0f },
        { 24.0f, 0.0f, 2.0f },    { 20.0f, 0.0f, -14.0f },  { 9.0f, 0.0f, -22.0f },
        { -6.0f, 0.0f, -24.0f },  { -28.0f, 0.0f, -22.0f }, { 28.0f, 0.0f, -26.0f },
        { -26.0f, 0.0f,  8.0f },
        { -15.0f, 0.0f, 19.0f },
        {  -2.0f, 0.0f, 29.0f },
        {  13.0f, 0.0f, 27.0f },
        {  29.0f, 0.0f, 12.0f },
        {  30.0f, 0.0f, -9.0f },
        {   2.0f, 0.0f, -29.0f },
        { -20.0f, 0.0f, -18.0f }
    };

    float escalasArboles[MAX_ARBOLES] = {
        1.0f, 1.3f, 0.9f, 1.2f, 1.0f, 1.4f,
        0.8f, 1.1f, 1.3f, 0.9f, 1.2f, 1.0f,
        1.1f, 0.9f, 1.3f, 1.0f, 1.2f, 0.8f, 1.4f, 1.1f
    };

    //  APLICAR ILUMINACIÓN A LOS MODELOS 

    // Coraline
    for (int i = 0; i < modelo.materialCount; i++)
    {
        modelo.materials[i].shader = shaderIluminacion;
    }

    // Terreno
    for (int i = 0; i < terreno.materialCount; i++)
    {
        terreno.materials[i].shader = shaderIluminacion;
    }

    // Llaves
    for (int i = 0; i < modeloLlave.materialCount; i++)
    {
        modeloLlave.materials[i].shader = shaderIluminacion;
    }

    // Modelo del villano
    if (villano.cargado)
    {
        for (int i = 0; i < villano.modelo.materialCount; i++)
        {
            villano.modelo.materials[i].shader = shaderIluminacion;
        }
    }

    SetTargetFPS(60);

    //  CIELO 
    Mesh cuboCielo = GenMeshCube(1.0f, 1.0f, 1.0f);
    Model skybox = LoadModelFromMesh(cuboCielo);

    // Shader que se encarga de dibujar el cielo
    skybox.materials[0].shader = LoadShader(
        "shaders/glsl330/skybox.vs",
        "shaders/glsl330/skybox.fs"
    );

    // Valores que necesita el shader del cielo
    int mapaEntorno = MATERIAL_MAP_CUBEMAP;
    int corregirGamma = 0;
    int imagenVolteada = 1;
    int unidadTextura = 0;

    SetShaderValue(
        skybox.materials[0].shader,
        GetShaderLocation(skybox.materials[0].shader, "environmentMap"),
        &mapaEntorno,
        SHADER_UNIFORM_INT
    );

    SetShaderValue(
        skybox.materials[0].shader,
        GetShaderLocation(skybox.materials[0].shader, "doGamma"),
        &corregirGamma,
        SHADER_UNIFORM_INT
    );

    SetShaderValue(
        skybox.materials[0].shader,
        GetShaderLocation(skybox.materials[0].shader, "vflipped"),
        &imagenVolteada,
        SHADER_UNIFORM_INT
    );

    // Shader que convierte la imagen panorámica en un cubemap
    Shader shaderCubemap = LoadShader(
        "shaders/glsl330/cubemap.vs",
        "shaders/glsl330/cubemap.fs"
    );

    SetShaderValue(
        shaderCubemap,
        GetShaderLocation(shaderCubemap, "equirectangularMap"),
        &unidadTextura,
        SHADER_UNIFORM_INT
    );

    // Imagen que se utilizará como fondo del escenario
    Texture2D panorama = LoadTexture("texturas/sky.png");
    SetTextureFilter(panorama, TEXTURE_FILTER_BILINEAR); // Suavizar la imagen durante la conversión

    // Crear el cubemap a partir de la imagen panorámica
    skybox.materials[0].maps[MATERIAL_MAP_CUBEMAP].texture =
        GenTextureCubemap(
            shaderCubemap,
            panorama,
            1024,
            PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
        );

    // Ya no se necesita la imagen original
    UnloadTexture(panorama);

    // BUCLE PRINCIPAL
    while (!WindowShouldClose())
    {
        float tiempo = GetFrameTime();

        //  MENÚ 
        if (estadoActual == MENU)
        {
            // La cámara gira alrededor del jardín mientras se muestra el menú
            float giroMenu = (float)GetTime() * 0.15f;
            camara.position = (Vector3){ sinf(giroMenu) * 16.0f, 6.0f, cosf(giroMenu) * 16.0f };
            camara.target = (Vector3){ 0.0f, 1.0f, -2.0f };

            if (IsKeyPressed(KEY_DOWN))
                opcionMenu++;
            if (IsKeyPressed(KEY_UP))
                opcionMenu--;

            // Mantener la selección dentro de las tres opciones
            if (opcionMenu < 0)
                opcionMenu = 2;
            if (opcionMenu > 2)
                opcionMenu = 0;

            // Ejecutar la opción seleccionada
            if (IsKeyPressed(KEY_ENTER))
            {
                if (opcionMenu == 0)
                {
                    // Preparar los eventos de las cinco escenas
                    liberarCola(&colaCinematica);
                    inicializarCola(&colaCinematica);

                    for (int i = 1; i <= 5; i++)
                    {
                        encolarEvento(&colaCinematica, i);
                    }

                    eventoActual = 0;

                    // Comenzar la historia desde la primera escena
                    tiempoCinematica = 0.0f;
                    escenaCinematica = 0;

                    estadoActual = CINEMATICA;
                }
                else if (opcionMenu == 1)
                {
                    estadoActual = EXPLORACION;
                }
                else
                {
                    break;
                }
            }
        }

        //  PANEL DE HISTORIAL 
        if (IsKeyPressed(KEY_H))
        {
            mostrarHistorial = !mostrarHistorial;
        }

        //  PAUSA 
        if ((estadoActual == CINEMATICA || estadoActual == EXPLORACION ||
             estadoActual == COMBATE) && IsKeyPressed(KEY_P))
        {
            // Guardar en la pila el estado en el que se encontraba el juego
            if (apilarEstado(&historialEstados, estadoActual))
            {
                estadoActual = PAUSA;
            }
        }
        else if (estadoActual == PAUSA &&
                 IsKeyPressed(KEY_P))
        {
            int estadoGuardado;

            // Recuperar el estado anterior para continuar la partida
            if (desapilarEstado(&historialEstados, &estadoGuardado))
            {
                estadoActual = (estadojuego)estadoGuardado;
            }
        }

        //  EXPLORACIÓN Y COMBATE 
        bool cercaDeLlave = false;
        caminando = false;   // Se activa cuando Coraline se mueve

        if (estadoActual == EXPLORACION || estadoActual == COMBATE)
        {
            // Controlar la cámara con el movimiento del mouse
            Vector2 mouse = GetMouseDelta();

            angulocamara += mouse.x * sensibilidad;
            inclinacionCamara -= mouse.y * sensibilidad;

            // Evitar que la cámara gire demasiado hacia arriba o hacia abajo
            if (inclinacionCamara < 0.1f)
                inclinacionCamara = 0.1f;

            if (inclinacionCamara > 1.2f)
                inclinacionCamara = 1.2f;

            // Movimiento de Coraline con WASD
            Vector3 movimiento = {0.0f, 0.0f, 0.0f};

            if (IsKeyDown(KEY_W))
                movimiento.z += 1.0f;

            if (IsKeyDown(KEY_S))
                movimiento.z -= 1.0f;

            if (IsKeyDown(KEY_A))
                movimiento.x -= 1.0f;

            if (IsKeyDown(KEY_D))
                movimiento.x += 1.0f;

            // Calcular hacia dónde se mueve la cámara sobre el suelo
            Vector3 adelante = { sinf(angulocamara), 0.0f, -cosf(angulocamara) };
            Vector3 derecha  = { cosf(angulocamara), 0.0f,  sinf(angulocamara) };

            if (Vector3Length(movimiento) > 0.0f)
            {
                // Normalizar el movimiento para mantener la misma velocidad en diagonal
                movimiento = Vector3Normalize(movimiento);

                // Convertir el movimiento según la orientación de la cámara
                Vector3 direccion = {
                    adelante.x * movimiento.z + derecha.x * movimiento.x,
                    0.0f,
                    adelante.z * movimiento.z + derecha.z * movimiento.x
                };

                posicioncoraline.x += direccion.x * velocidad * tiempo;
                posicioncoraline.z += direccion.z * velocidad * tiempo;

                // Girar el modelo hacia donde se está desplazando
                rotacioncoraline = atan2f(direccion.x, direccion.z) * RAD2DEG;

                // Activar la animación de movimiento
                caminando = true;
                tiempoCaminata += tiempo * 12.0f;
            }

            // Evitar que Coraline salga de los límites del terreno
            float limite = tamanoTerreno / 2.0f - 0.5f;
            posicioncoraline.x = Clamp(posicioncoraline.x, -limite, limite);
            posicioncoraline.z = Clamp(posicioncoraline.z, -limite, limite);

            //  SALTO Y GRAVEDAD 
            if (IsKeyPressed(KEY_SPACE) && aire == 0)
            {
                velocidadsalto = Fsalto;
                aire = 1;
            }

            if (aire == 1)
            {
                posicioncoraline.y += velocidadsalto * tiempo;
                velocidadsalto -= gravedad * tiempo;

                // Cuando llega al suelo, se detiene el salto
                if (posicioncoraline.y <= 0.0f)
                {
                    posicioncoraline.y = 0.0f;
                    velocidadsalto = 0.0f;
                    aire = 0;
                }
            }

            //  RECOLECCIÓN DE LLAVES 
            if (estadoActual == EXPLORACION)
            {
                for (int i = 0; i < MAX_LLAVES; i++)
                {
                    if (!llaves[i].recolectado)
                    {
                        bool cerca = CheckCollisionSpheres(
                            posicioncoraline,
                            1.0f,
                            llaves[i].posicion,
                            llaves[i].radioColision
                        );

                        if (cerca)
                        {
                            cercaDeLlave = true;

                            if (IsKeyPressed(KEY_E))
                            {
                                llaves[i].recolectado = true;

                                insertarNodo(&coleccionables, llaves[i].id);
                            }
                        }
                    }
                }

                // El combate comienza cuando Coraline consigue las tres llaves
                if (contarNodos(coleccionables) >= MAX_LLAVES)
                {
                    estadoActual = COMBATE;
                }
            }

            //  ACTUALIZAR CÁMARA 
            Vector3 objetivoCamara = {
                posicioncoraline.x,
                posicioncoraline.y + 1.0f,
                posicioncoraline.z
            };

            // Calcular la posición de la cámara alrededor de Coraline
            camara.position.x = objetivoCamara.x -
                sinf(angulocamara) * cosf(inclinacionCamara) * distanciaCamara;

            camara.position.y = objetivoCamara.y +
                sinf(inclinacionCamara) * distanciaCamara;

            camara.position.z = objetivoCamara.z +
                cosf(angulocamara) * cosf(inclinacionCamara) * distanciaCamara;

            camara.target = objetivoCamara;

            // Mover ligeramente la cámara cuando Coraline recibe un golpe
            if (sacudidaCamara > 0.0f)
            {
                float fuerza = sacudidaCamara * 0.4f;
                camara.position.x += ((float)GetRandomValue(-100, 100) / 100.0f) * fuerza;
                camara.position.y += ((float)GetRandomValue(-100, 100) / 100.0f) * fuerza;
                camara.position.z += ((float)GetRandomValue(-100, 100) / 100.0f) * fuerza;
            }

            //  COMBATE 
            if (estadoActual == COMBATE)
            {
                // Actualizar los tiempos de espera de los ataques y efectos
                if (tiempoInvulnerable > 0.0f) tiempoInvulnerable -= tiempo;
                if (tiempoEntreAtaquesVillano > 0.0f) tiempoEntreAtaquesVillano -= tiempo;
                if (tiempoExpresionAtaque > 0.0f) tiempoExpresionAtaque -= tiempo;
                if (tiempoMensajeCombate > 0.0f) tiempoMensajeCombate -= tiempo;
                if (tiempoEntreAtaquesCoraline > 0.0f) tiempoEntreAtaquesCoraline -= tiempo;
                if (tiempoReaccionVillano > 0.0f) tiempoReaccionVillano -= tiempo;
                if (tiempoSacudidaVillano > 0.0f) tiempoSacudidaVillano -= tiempo;
                if (sacudidaCamara > 0.0f) sacudidaCamara -= tiempo;
                if (tiempoDestello > 0.0f) tiempoDestello -= tiempo;

                // Mantener visible el aviso de ataque durante medio segundo
                if (tiempoMensajeEsfera > 0.0f)
                {
                    tiempoMensajeEsfera -= tiempo;
                }
                else
                {
                    ataqueCoralineActivo = false;
                }

                // Actualizar las partículas que aparecen al impactar
                for (int i = 0; i < MAX_PARTICULAS; i++)
                {
                    if (!particulas[i].activa) continue;

                    particulas[i].vida -= tiempo;
                    if (particulas[i].vida <= 0.0f)
                    {
                        particulas[i].activa = false;
                        continue;
                    }

                    particulas[i].posicion = Vector3Add(particulas[i].posicion,
                        Vector3Scale(particulas[i].velocidad, tiempo));
                    particulas[i].velocidad.y -= 5.0f * tiempo;
                }

                // Posiciones desde donde salen los proyectiles
                Vector3 centroVillano = { 0.0f, 1.0f, -4.0f };
                Vector3 origenCoraline = { posicioncoraline.x, posicioncoraline.y + 1.0f, posicioncoraline.z };
                Vector3 origenVillano = { centroVillano.x, centroVillano.y, centroVillano.z + 0.45f };
                Vector3 objetivoVillano = { centroVillano.x, 0.9f, centroVillano.z };
                Vector3 posicionCoralineCombate = { posicioncoraline.x, 0.0f, posicioncoraline.z };
                Vector3 centroVillanoSuelo = { centroVillano.x, 0.0f, centroVillano.z };
                float distanciaAlVillano = Vector3Distance(posicionCoralineCombate, centroVillanoSuelo);

                //  ATAQUE DE CORALINE 
                // Coraline lanza una esfera celeste al presionar E
                if (IsKeyPressed(KEY_E) && distanciaAlVillano <= 9.0f &&
                    tiempoEntreAtaquesCoraline <= 0.0f && vidaVillano > 0)
                {
                    for (int i = 0; i < MAX_PROYECTILES; i++)
                    {
                        if (!proyectiles[i].activo)
                        {
                            Vector3 direccion = Vector3Subtract(objetivoVillano, origenCoraline);
                            if (Vector3Length(direccion) > 0.001f) direccion = Vector3Normalize(direccion);

                            CrearProyectil(&proyectiles[i], origenCoraline, direccion,
                                           13.0f, 0.22f, 20, false, SKYBLUE);

                            tiempoEntreAtaquesCoraline = 0.55f;
                            ataqueCoralineActivo = true;
                            tiempoMensajeEsfera = 0.5f;
                            break;
                        }
                    }
                }

                //  ATAQUE DEL VILLANO 
                ataqueVillanoActivo = (tiempoEntreAtaquesVillano <= 0.8f);

                // Revisar la distancia para saber qué ataque utilizar
                ataqueRapidoElegido = false;

                if (arbolVillano != NULL)
                {
                    ataqueRapidoElegido =
                        (distanciaAlVillano <= arbolVillano->distanciaLimite);
                }

                if (tiempoEntreAtaquesVillano <= 0.0f && vidaVillano > 0)
                {
                    // Valores que se utilizan si no se puede consultar el árbol
                    float velocidadAtaque = 7.0f;
                    float radioAtaque = 0.55f;
                    int danioAtaque = 15;
                    float enfriamientoAtaque = 2.8f;
                    Color colorAtaque = PURPLE;

                    // El árbol de decisiones determina el tipo de ataque
                    TipoNodoArbol accionElegida = ACCION_ATAQUE_ALCANCE;

                    if (arbolVillano != NULL &&
                        arbolVillano->izquierda != NULL &&
                        arbolVillano->derecha != NULL)
                    {
                        accionElegida = decidirAtaque(arbolVillano, distanciaAlVillano);
                    }

                    // Valores del ataque rápido
                    if (accionElegida == ACCION_ATAQUE_RAPIDO)
                    {
                        velocidadAtaque = 11.0f;
                        radioAtaque = 0.20f;
                        danioAtaque = 10;
                        enfriamientoAtaque = 1.8f;
                        colorAtaque = ORANGE;

                        TraceLog(LOG_INFO,
                            "VILLANO: ATAQUE RAPIDO | Distancia: %.2f",
                            distanciaAlVillano);
                    }
                    // Valores del ataque de alcance
                    else
                    {
                        velocidadAtaque = 7.0f;
                        radioAtaque = 0.55f;
                        danioAtaque = 15;
                        enfriamientoAtaque = 2.8f;
                        colorAtaque = PURPLE;

                        TraceLog(LOG_INFO,
                            "VILLANO: ATAQUE DE ALCANCE | Distancia: %.2f",
                            distanciaAlVillano);
                    }

                    // Crear la esfera y dirigirla hacia Coraline
                    for (int i = 0; i < MAX_PROYECTILES; i++)
                    {
                        if (!proyectiles[i].activo)
                        {
                            Vector3 objetivo = {
                                posicioncoraline.x,
                                posicioncoraline.y + 0.85f,
                                posicioncoraline.z
                            };

                            Vector3 direccion = Vector3Subtract(objetivo, origenVillano);

                            if (Vector3Length(direccion) > 0.001f)
                            {
                                direccion = Vector3Normalize(direccion);
                            }

                            CrearProyectil(&proyectiles[i], origenVillano, direccion,
                                           velocidadAtaque, radioAtaque, danioAtaque,
                                           true, colorAtaque);

                            break;
                        }
                    }

                    // Establecer el tiempo que debe esperar para volver a atacar
                    tiempoEntreAtaquesVillano = enfriamientoAtaque;

                    ataqueVillanoActivo = false;

                    CambiarExpresionVillano(&villano, VILLANO_ENOJADO);

                    tiempoExpresionAtaque = 0.65f;
                    tiempoReaccionVillano = 0.65f;
                }


                // Mover los proyectiles y revisar si golpean a algún personaje
                for (int i = 0; i < MAX_PROYECTILES; i++)
                {
                    if (!proyectiles[i].activo) continue;

                    proyectiles[i].posicion = Vector3Add(
                        proyectiles[i].posicion,
                        Vector3Scale(proyectiles[i].direccion, proyectiles[i].velocidad * tiempo)
                    );

                    // Agregar una estela detrás de cada esfera
                    CrearEstela(particulas, proyectiles[i].posicion, proyectiles[i].color);

                    if (proyectiles[i].esVillano)
                    {
                        // Revisar si la esfera del villano golpea a Coraline
                        Vector3 centroCoraline = { posicioncoraline.x, posicioncoraline.y + 0.85f, posicioncoraline.z };
                        if (CheckCollisionSpheres(proyectiles[i].posicion, proyectiles[i].radio,
                                                  centroCoraline, 0.65f))
                        {
                            CrearParticulasImpacto(particulas, proyectiles[i].posicion, PINK);

                            // Mostrar un destello rosado en el lugar del golpe
                            tiempoDestello = 0.35f;
                            posicionDestello = proyectiles[i].posicion;
                            colorDestello = (Vector3){ 2.0f, 0.3f, 0.6f };
                            if (tiempoInvulnerable <= 0.0f)
                            {
                                vidaCoraline -= proyectiles[i].danio;
                                if (vidaCoraline < 0) vidaCoraline = 0;
                                tiempoInvulnerable = 1.0f;
                                sacudidaCamara = 0.35f;
                            }
                            proyectiles[i].activo = false;
                        }
                    }
                    // Revisar si la esfera de Coraline golpea al villano
                    else if (CheckCollisionSpheres(proyectiles[i].posicion, proyectiles[i].radio,
                                                   objetivoVillano, 0.95f))
                    {
                        CrearParticulasImpacto(particulas, proyectiles[i].posicion, SKYBLUE);

                        // Mostrar un destello celeste cuando recibe el impacto
                        tiempoDestello = 0.35f;
                        posicionDestello = proyectiles[i].posicion;
                        colorDestello = (Vector3){ 0.3f, 1.0f, 2.0f };
                        vidaVillano -= proyectiles[i].danio;
                        if (vidaVillano < 0) vidaVillano = 0;
                        proyectiles[i].activo = false;
                        CambiarExpresionVillano(&villano, VILLANO_ENOJADO);
                        tiempoExpresionAtaque = 0.45f;
                        tiempoReaccionVillano = 0.45f;
                        tiempoSacudidaVillano = 0.35f;
                    }

                    // Eliminar las esferas que salen de los límites del escenario
                    if (fabsf(proyectiles[i].posicion.x) > 35.0f ||
                        fabsf(proyectiles[i].posicion.z) > 35.0f ||
                        proyectiles[i].posicion.y < -2.0f || proyectiles[i].posicion.y > 15.0f)
                    {
                        proyectiles[i].activo = false;
                    }
                }

                // Cambiar la expresión del villano cuando termina su reacción
                if (tiempoExpresionAtaque <= 0.0f && !ataqueVillanoActivo)
                {
                    // La expresión cambia según la vida que le queda a cada personaje
                    CambiarExpresionVillano(&villano, vidaVillano <= 30 ? VILLANO_TRISTE :
                                            vidaCoraline <= 30 ? VILLANO_FELIZ : VILLANO_SERIO);
                }

                if (vidaVillano <= 0)
                {
                    estadoActual = VICTORIA;
                }
                else if (vidaCoraline <= 0)
                {
                    estadoActual = DERROTA;
                }
            }
        }

        //  REINICIAR PARTIDA 
        // Permite volver a empezar desde la pausa o las pantallas finales
        if ((estadoActual == PAUSA || estadoActual == VICTORIA || estadoActual == DERROTA) &&
            IsKeyPressed(KEY_R))
        {
            // Recuperar la vida de ambos personajes
            vidaCoraline = 100;
            vidaVillano = 100;

            // Volver los temporizadores a sus valores iniciales
            tiempoEntreAtaquesVillano = 2.8f;
            tiempoEntreAtaquesCoraline = 0.0f;
            tiempoInvulnerable = 0.0f;
            tiempoExpresionAtaque = 0.0f;
            tiempoReaccionVillano = 0.0f;
            tiempoSacudidaVillano = 0.0f;
            tiempoMensajeCombate = 3.0f;
            tiempoMensajeEsfera = 0.0f;
            sacudidaCamara = 0.0f;
            tiempoDestello = 0.0f;

            // Desactivar los ataques anteriores
            ataqueRapidoElegido = false;
            ataqueVillanoActivo = false;
            ataqueCoralineActivo = false;

            // Desactivar todos los proyectiles y partículas
            for (int i = 0; i < MAX_PROYECTILES; i++)
                proyectiles[i].activo = false;

            for (int i = 0; i < MAX_PARTICULAS; i++)
                particulas[i].activa = false;

            // Vaciar la lista de llaves conseguidas
            liberarLista(coleccionables);
            coleccionables = NULL;

            // Colocar nuevamente las llaves en el mapa
            for (int i = 0; i < MAX_LLAVES; i++)
                llaves[i].recolectado = false;

            // Regresar a Coraline a su posición inicial
            posicioncoraline = (Vector3){ 0.0f, 0.0f, 0.0f };
            rotacioncoraline = 0.0f;
            velocidadsalto = 0.0f;
            aire = 0;

            // Restablecer la cámara
            angulocamara = 0.0f;
            inclinacionCamara = 0.7f;

            // El villano vuelve a su expresión inicial
            CambiarExpresionVillano(&villano, VILLANO_SERIO);

            // Vaciar las estructuras para que no se acumulen datos de la partida anterior
            liberarCola(&colaCinematica);
            inicializarCola(&colaCinematica);
            liberarPila(&historialEstados);
            inicializarPila(&historialEstados);

            // Dejar la cinemática lista para comenzar otra vez
            tiempoCinematica = 0.0f;
            escenaCinematica = 0;

            // Volver al menú principal
            opcionMenu = 0;
            estadoActual = MENU;
        }

        //  CINEMÁTICA 
        if (estadoActual == CINEMATICA)
        {
            // Con ESPACIO se pasa directamente a la siguiente escena
            if (IsKeyPressed(KEY_SPACE))
            {
                tiempoCinematica = (escenaCinematica + 1) * duracionEscena;
            }

            tiempoCinematica += tiempo;

            escenaCinematica = (int)(tiempoCinematica / duracionEscena);

            // Ejecutar los eventos correspondientes a cada escena
            while (eventoActual < escenaCinematica + 1)
            {
                int siguienteEvento;

                if (desencolarEvento(&colaCinematica, &siguienteEvento))
                {
                    eventoActual = siguienteEvento;

                    TraceLog(LOG_INFO,
                        "CINEMATICA: EVENTO %d EJECUTADO",
                        eventoActual);
                }
                else
                {
                    break;
                }
            }

            if (escenaCinematica >= 5)
            {
                estadoActual = EXPLORACION;

                tiempoCinematica = 0.0f;
                escenaCinematica = 0;
            }
            else
            {
                // Calcular cuánto ha avanzado la escena actual
                float progreso = fmodf(tiempoCinematica, duracionEscena)
                                 / duracionEscena;

                // Suavizar el cambio entre las posiciones de cámara
                progreso = progreso * progreso * (3.0f - 2.0f * progreso);

                int siguienteEscena = escenaCinematica + 1;

                if (siguienteEscena > 4)
                    siguienteEscena = 4;

                // Interpolar la posición y el punto al que mira la cámara
                camara.position = Vector3Lerp(
                    posicionesCamara[escenaCinematica],
                    posicionesCamara[siguienteEscena],
                    progreso
                );

                camara.target = Vector3Lerp(
                    objetivosCamara[escenaCinematica],
                    objetivosCamara[siguienteEscena],
                    progreso
                );
            }
        }

        //  ILUMINACIÓN DINÁMICA 
        float tiempoTotal = (float)GetTime();

        // La luz del villano cambia de intensidad y aumenta cuando ataca o recibe daño
        float pulso = 1.0f + sinf(tiempoTotal * 3.0f) * 0.25f;
        if (tiempoReaccionVillano > 0.0f)
        {
            pulso += 0.8f;
        }
        posicionesLuces[0] = posicionLuzPuntual;
        posicionesLuces[0].y += sinf(tiempoTotal * 2.0f) * 0.15f;
        coloresLuces[0] = Vector3Scale(colorPuntual, pulso);

        // Luz de la linterna de Coraline con un parpadeo ligero
        float parpadeo = 0.9f + sinf(tiempoTotal * 9.0f) * 0.05f + sinf(tiempoTotal * 23.0f) * 0.05f;
        posicionesLuces[1] = (Vector3){ posicioncoraline.x, posicioncoraline.y + 2.2f, posicioncoraline.z };
        coloresLuces[1] = (Vector3){ 1.0f * parpadeo, 0.7f * parpadeo, 0.4f * parpadeo };

        // La tercera luz cambia de lugar según lo que esté haciendo Coraline
        posicionesLuces[2] = Vector3Zero();
        coloresLuces[2] = Vector3Zero();

        if (estadoActual == COMBATE)
        {
            for (int i = 0; i < MAX_PROYECTILES; i++)
            {
                if (proyectiles[i].activo)
                {
                    Vector4 colorNormalizado = ColorNormalize(proyectiles[i].color);
                    posicionesLuces[2] = proyectiles[i].posicion;
                    coloresLuces[2] = (Vector3){
                        colorNormalizado.x * 2.0f,
                        colorNormalizado.y * 2.0f,
                        colorNormalizado.z * 2.0f
                    };
                    break;
                }
            }
        }
        else if (estadoActual == EXPLORACION)
        {
            // Buscar la llave que esté más cerca de Coraline
            float menorDistancia = 1000.0f;

            for (int i = 0; i < MAX_LLAVES; i++)
            {
                if (!llaves[i].recolectado)
                {
                    float distanciaLlave = Vector3Distance(posicioncoraline, llaves[i].posicion);

                    if (distanciaLlave < menorDistancia)
                    {
                        menorDistancia = distanciaLlave;
                        posicionesLuces[2] = llaves[i].posicion;
                        posicionesLuces[2].y += 0.5f;

                        float brilloLlave = 1.0f + sinf(tiempoTotal * 4.0f) * 0.3f;
                        coloresLuces[2] = (Vector3){ 1.2f * brilloLlave, 0.9f * brilloLlave, 0.3f * brilloLlave };
                    }
                }
            }
        }

        // La última luz aparece por un momento en el lugar de cada impacto
        posicionesLuces[3] = Vector3Zero();
        coloresLuces[3] = Vector3Zero();

        if (tiempoDestello > 0.0f)
        {
            posicionesLuces[3] = posicionDestello;
            coloresLuces[3] = Vector3Scale(colorDestello, tiempoDestello / 0.35f);
        }

        // Actualizar la posición de la cámara y las luces en el shader
        SetShaderValue(shaderIluminacion, ubicacionVista, &camara.position, SHADER_UNIFORM_VEC3);
        SetShaderValueV(shaderIluminacion, ubicacionLucesPos, posicionesLuces, SHADER_UNIFORM_VEC3, NUM_LUCES);
        SetShaderValueV(shaderIluminacion, ubicacionLucesCol, coloresLuces, SHADER_UNIFORM_VEC3, NUM_LUCES);

        // DIBUJADO
        if (estadoActual != PAUSA) ActualizarVillano(&villano, GetFrameTime());
        if (IsKeyPressed(KEY_C)) modoCamara = (modoCamara + 1) % 3;
        if (IsKeyPressed(KEY_M)) verGrafo = !verGrafo;

        Camera3D vista = camara;   // Se modifica esta copia sin alterar la cámara original
        if (estadoActual == EXPLORACION || estadoActual == COMBATE)
        {
            if (modoCamara == 1)
            {
                vista.projection = CAMERA_ORTHOGRAPHIC;
                vista.fovy = 30.0f;
                vista.position = Vector3Add(posicioncoraline, (Vector3){ 0.0f, 30.0f, 0.0f });
                vista.target = posicioncoraline;
                vista.up = (Vector3){ sinf(angulocamara), 0.0f, -cosf(angulocamara) };
            }
            else if (modoCamara == 2)
            {
                vista.position = (Vector3){ 0.0f, 1.5f, 0.0f };
                vista.target = (Vector3){ 0.0f, 1.0f, -4.0f };
            }
        }

        // En pausa se muestra el estado que quedó guardado en la pila
        int visible = estadoActual;
        if (visible == PAUSA && historialEstados.cima) visible = historialEstados.cima->estado;

        BeginDrawing();

        ClearBackground(BLUE);

        BeginMode3D(vista);

        // Dibujar el cielo por dentro del cubo
        rlDisableBackfaceCulling();
        rlDisableDepthMask();

        DrawModel(
            skybox,
            camara.position,
            1.0f,
            WHITE
        );

        rlEnableBackfaceCulling();
        rlEnableDepthMask();

        //  TERRENO Y CORALINE 
        SetShaderValue(shaderIluminacion, GetShaderLocation(shaderIluminacion, "material"),
                       (float[4]){ 1.0f, 1.0f, 0.1f, 8.0f }, SHADER_UNIFORM_VEC4);
        DrawModel(terreno, (Vector3){0.0f, 0.0f, 0.0f}, 1.0f, WHITE);

        // Pequeño rebote y estiramiento cuando Coraline camina
        Vector3 posicionDibujoCoraline = posicioncoraline;
        float estiramientoCoraline = 1.0f;

        if (caminando && aire == 0)
        {
            posicionDibujoCoraline.y += fabsf(sinf(tiempoCaminata)) * 0.08f;
            estiramientoCoraline = 1.0f + sinf(tiempoCaminata * 2.0f) * 0.03f;
        }

        SetShaderValue(shaderIluminacion, GetShaderLocation(shaderIluminacion, "material"),
                       (float[4]){ 1.2f, 1.1f, 0.6f, 24.0f }, SHADER_UNIFORM_VEC4);
        DrawModelEx(
            modelo,
            posicionDibujoCoraline,
            (Vector3){0.0f, 1.0f, 0.0f},
            rotacioncoraline + correccionModelo,
            (Vector3){1.0f, estiramientoCoraline, 1.0f},
            WHITE
        );

        //  ÁRBOLES 
        if (arbolCargado)
        {
          SetShaderValue(shaderIluminacion, GetShaderLocation(shaderIluminacion, "material"),
                       (float[4]){ 1.0f, 1.0f, 0.1f, 8.0f }, SHADER_UNIFORM_VEC4);
        for (int i = 0; i < MAX_ARBOLES; i++)
{
    float escala = escalasArboles[i] * escalaBaseArbol;
    float giroArbol = (float)(i * 53);

    Vector3 posicionArbol = {
        posicionesArboles[i].x,
        posicionesArboles[i].y + ajusteAlturaArbol,
        posicionesArboles[i].z
    };

    Vector3 escalaArbol = { escala, escala, escala };

    // Colocar un tipo de árbol en las posiciones pares y otro en las impares
    if (i % 2 == 0 && arbolCargado)
    {
        DrawModelEx(
            modeloArbol,
            posicionArbol,
            (Vector3){0.0f, 1.0f, 0.0f},
            giroArbol,
            escalaArbol,
            WHITE
        );
    }
    else if (i % 2 != 0 && arbol2Cargado)
    {
        DrawModelEx(
            modeloArbol2,
            posicionArbol,
            (Vector3){0.0f, 1.0f, 0.0f},
            giroArbol,
            escalaArbol,
            WHITE
        );
    }
}
        }

        //  LUCIÉRNAGAS 
        float tiempoLuciernagas = (float)GetTime();
        Color colorLuciernaga = { 200, 255, 120, 255 };

        for (int i = 0; i < MAX_LUCIERNAGAS; i++)
        {
            float fase = luciernagas[i].fase;
            float rapidez = luciernagas[i].rapidez;

            Vector3 posicionLuciernaga = {
                luciernagas[i].base.x + sinf(tiempoLuciernagas * rapidez + fase) * 1.2f,
                luciernagas[i].base.y + sinf(tiempoLuciernagas * rapidez * 1.7f + fase) * 0.4f,
                luciernagas[i].base.z + cosf(tiempoLuciernagas * rapidez + fase) * 1.2f
            };

            // El brillo de cada luciérnaga cambia de forma independiente
            float brilloLuciernaga = 0.5f + 0.5f * sinf(tiempoLuciernagas * 3.0f + fase * 5.0f);

            DrawSphere(posicionLuciernaga, 0.15f, Fade(colorLuciernaga, 0.12f * brilloLuciernaga));
            DrawSphere(posicionLuciernaga, 0.05f, Fade(colorLuciernaga, 0.4f + 0.6f * brilloLuciernaga));
        }

        // Dibujar las llaves que todavía no se han recogido
        for (int i = 0; i < MAX_LLAVES; i++)
        {
            if (!llaves[i].recolectado)
            {
                // La llave gira sobre sí misma y sube y baja ligeramente
                float giroLlave = (float)GetTime() * 90.0f;
                float alturaLlave = llaves[i].posicion.y -0.3 + sinf((float)GetTime() * 2.5f + (float)i) * 0.15f;
                Vector3 posicionLlave = { llaves[i].posicion.x, alturaLlave, llaves[i].posicion.z };

                DrawModelEx(
                    modeloLlave,
                    posicionLlave,
                    (Vector3){0.0f, 1.0f, 0.0f},
                    giroLlave,
                    (Vector3){0.4f, 0.4f, 0.4f},
                    WHITE
                );

                // Halo dorado para que sea más fácil encontrarla
                float brilloHalo = 0.12f + 0.06f * sinf((float)GetTime() * 4.0f + (float)i);
                DrawSphere(posicionLlave, 0.6f, Fade(GOLD, brilloHalo));
            }
        }

        //  VILLANO Y ELEMENTOS DEL COMBATE 

        SetShaderValue(shaderIluminacion, GetShaderLocation(shaderIluminacion, "material"),
                       (float[4]){ 1.4f, 1.0f, 1.2f, 48.0f }, SHADER_UNIFORM_VEC4);

        // El villano aparece durante las últimas escenas de la cinemática
        if (visible == CINEMATICA && escenaCinematica >= 2)
        {
            Vector3 posicionVillano = { 0.0f, 1.0f, -4.0f };
            posicionVillano.y += sinf((float)GetTime() * 2.0f) * 0.15f;

            DibujarVillano(
                &villano,
                posicionVillano,
                1.2f,
                0.0f
            );
        }

        if (visible == COMBATE)
        {
            Vector3 posicionVillano = { 0.0f, 1.0f, -4.0f };
            posicionVillano.y += sinf((float)GetTime() * 2.0f) * 0.15f;
            float escalaVillano = 1.2f;
            float giroVillano = 0.0f;

            // El rostro cambia de tamaño y tiembla cuando ocurre un ataque
            if (tiempoReaccionVillano > 0.0f)
                escalaVillano += sinf((float)GetTime() * 24.0f) * 0.055f;
            if (tiempoSacudidaVillano > 0.0f)
                giroVillano = sinf((float)GetTime() * 75.0f) * 5.0f;
            DibujarVillano(&villano, posicionVillano, escalaVillano, giroVillano);

            // Dibujar las partículas mientras sigan activas
            for (int i = 0; i < MAX_PARTICULAS; i++)
            {
                if (particulas[i].activa)
                {
                    float proporcionVida = particulas[i].vida / particulas[i].vidaMaxima;
                    Color colorParticula = Fade(particulas[i].color, proporcionVida);
                    float radioParticula = particulas[i].radio * (0.5f + proporcionVida);
                    DrawSphere(particulas[i].posicion, radioParticula, colorParticula);
                }
            }

            // Esferas de ambos personajes: moradas para el villano y celestes para Coraline
            for (int i = 0; i < MAX_PROYECTILES; i++)
            {
                if (proyectiles[i].activo)
                {
                    Color color = proyectiles[i].color;

                    // Dibujar un halo alrededor de cada esfera
                    DrawSphere(proyectiles[i].posicion, proyectiles[i].radio * 1.75f,
                               Fade(color, 0.22f));

                    // Parte central y contorno de la esfera
                    DrawSphere(proyectiles[i].posicion, proyectiles[i].radio, color);
                    DrawSphereWires(proyectiles[i].posicion, proyectiles[i].radio * 1.25f,
                                    8, 8, Fade(WHITE, 0.85f));
                }
            }
        }

        if (verGrafo && (visible == COMBATE || visible == CINEMATICA))
            DibujarGrafoVillano((Vector3){ 0.0f, 1.0f, -4.0f }, 1.2f);

        EndMode3D();

        // Mostrar el aviso cuando Coraline está cerca de una llave
        if (cercaDeLlave && estadoActual == EXPLORACION)
        {
            DrawText(
                "PRESIONA E PARA RECOGER LA LLAVE",
                350, 500, 20, YELLOW
            );
        }

        //  INTERFAZ 
        // Menú principal
        if (estadoActual == MENU)
        {
            DrawRectangle(
                0, 0,
                1080, 600,
                Fade(BLACK, 0.75f)
            );

            DrawText(
                "CORALINE",
                390, 140,
                60,
                WHITE
            );

            DrawText(
                "              The garden",
                340, 215,
                25,
                LIGHTGRAY
            );

            const char *opciones[3] = { "CINEMATICA E HISTORIA", "PARTIDA DIRECTA", "SALIR" };
            for (int i = 0; i < 3; i++)
                DrawText(opciones[i], 390, 310 + i * 50, 25, opcionMenu == i ? PINK : WHITE);

            DrawText(
                "USA LAS FLECHAS Y ENTER",
                390, 500,
                20,
                LIGHTGRAY
            );
        }

        // Información que aparece durante la partida
        if (estadoActual == EXPLORACION ||
            estadoActual == COMBATE ||
            estadoActual == PAUSA)
        {
            // Fondo de la barra de vida
            DrawRectangle(20, 20, 204, 25, BLACK);

            // Barra que muestra la vida actual de Coraline
            DrawRectangle(
                22, 22,
                (int)(Clamp((float)vidaCoraline, 0.0f, 100.0f) * 2.0f),
                21,
                PINK
            );

            DrawText(
                "VIDA DE CORALINE",
                20, 52,
                11,
                WHITE
            );

            DrawText(
                TextFormat(
                    "OBJETOS: %i / 3",
                    contarNodos(coleccionables)
                ),
                20, 85,
                14,
                WHITE
            );

            if(estadoActual==EXPLORACION || estadoActual==PAUSA ){
                DrawText(
                    "WASD: MOVER | ESPACIO: SALTAR | P: PAUSA",
                    20, 560,
                    15,
                    WHITE
                );
             }
        }

        // Información adicional durante el combate
        if (estadoActual == COMBATE)
        {
            DrawRectangle(820, 20, 240, 22, DARKGRAY);
            DrawRectangle(822, 22, (int)(Clamp((float)vidaVillano, 0.0f, 100.0f) * 2.36f), 18, PURPLE);
            DrawText("ENERGIA DEL VILLANO", 820, 47, 13, WHITE);
            DrawText(
                "E: ATACAR | WASD: MOVER Y ESQUIVAR | ESPACIO: SALTAR | P: PAUSA",
                150, 560,
                15, WHITE
            );
            if (tiempoMensajeCombate > 0.0f)
            {
                DrawText("¡LANZA ESFERAS CELESTES Y ESQUIVA LAS MORADAS!", 245, 110, 22, PINK);
            }

            if (ataqueVillanoActivo)
            {
                if (ataqueRapidoElegido)
                {
                    DrawText(
                        "¡ATAQUE RAPIDO NARANJA! ESQUIVA",
                        350, 145, 20, ORANGE
                    );
                }
                else
                {
                    DrawText(
                        "¡ATAQUE DE ALCANCE MORADO! ESQUIVA",
                        330, 145, 20, PURPLE
                    );
                }
            }

            if (ataqueCoralineActivo)
            {
                DrawText("¡ESFERA LANZADA!", 455, 185, 22, SKYBLUE);
            }

            if (tiempoInvulnerable > 0.0f)
            {
                DrawRectangle(0, 0, 1080, 600, Fade(RED, 0.12f));
            }

            // Los bordes se iluminan en rojo cuando a Coraline le queda poca vida
            if (vidaCoraline <= 30 && vidaCoraline > 0)
            {
                float latido = 0.06f + 0.05f * sinf((float)GetTime() * 6.0f);
                DrawRectangle(0, 0, 1080, 600, Fade(RED, latido));
            }
        }

        //  PANTALLAS FINALES 
        if (estadoActual == VICTORIA || estadoActual == DERROTA)
        {
            DrawRectangle(0, 0, 1080, 600, Fade(BLACK, 0.82f));
            if (estadoActual == VICTORIA)
            {
                DrawText("¡HAS DERROTADO AL VILLANO!", 245, 220, 38, GOLD);
            }
            else
            {
                DrawText("EL VILLANO TE HA DERROTADO", 245, 220, 38, RED);
                DrawText("INTENTALO DE NUEVO", 405, 285, 24, WHITE);
            }
            DrawText("PRESIONA R PARA VOLVER AL MENU", 350, 370, 22, LIGHTGRAY);
        }

        //  CINEMÁTICA 
        if (estadoActual == CINEMATICA)
        {
            // Fondo oscuro para que se puedan leer los subtítulos
            DrawRectangle(
                0,
                440,
                GetScreenWidth(),
                160,
                Fade(BLACK, 0.65f)
            );

            DrawText("CORALINE: THE GARDEN", 35, 455, 20, SKYBLUE);

            const char *texto = "";

            switch (escenaCinematica)
            {
                case 0:
                    texto = "Coraline habia llegado a un jardin desconocido...";
                    break;

                case 1:
                    texto = "Algo en aquel lugar parecia observarla.";
                    break;

                case 2:
                    texto = "Una presencia misteriosa finalmente se revelo.";
                    break;

                case 3:
                    texto = "VILLANO: No debiste venir hasta aqui...";
                    break;

                case 4:
                    texto = "Coraline tendria que encontrar las tres llaves.";
                    break;
            }

            DrawText(texto, 35, 505, 22, WHITE);

            // Indicar que se puede avanzar con ESPACIO
            DrawText("ESPACIO: SIGUIENTE ESCENA", 35, 560, 16, LIGHTGRAY);

            DrawText(
                TextFormat("ESCENA %i / 5", escenaCinematica + 1),
                900, 560, 18, LIGHTGRAY
            );
        }

        //  PANEL DE LA PILA 
        if (mostrarHistorial)
        {
            DrawRectangle(760, 100, 290, 300, Fade(BLACK, 0.85f));

            DrawRectangleLines(760, 100, 290, 300, SKYBLUE);

            DrawText("PILA DE ESTADOS", 785, 115, 20, SKYBLUE);

            DrawText("CIMA", 785, 150, 16, YELLOW);

            NodoPila *actual = historialEstados.cima;

            int posicionY = 180;

            if (actual == NULL)
            {
                DrawText("PILA VACIA", 785, posicionY, 18, GRAY);
            }

            // Recorrer los estados guardados y mostrarlos en pantalla
            while (actual != NULL && posicionY < 370)
            {
                const char *nombreEstado = "DESCONOCIDO";

                switch (actual->estado)
                {
                    case MENU:
                        nombreEstado = "MENU";
                        break;

                    case CINEMATICA:
                        nombreEstado = "CINEMATICA";
                        break;

                    case EXPLORACION:
                        nombreEstado = "EXPLORACION";
                        break;

                    case COMBATE:
                        nombreEstado = "COMBATE";
                        break;

                    case PAUSA:
                        nombreEstado = "PAUSA";
                        break;

                    case VICTORIA:
                        nombreEstado = "VICTORIA";
                        break;

                    case DERROTA:
                        nombreEstado = "DERROTA";
                        break;
                }

                DrawRectangle(785, posicionY, 235, 30, DARKBLUE);

                DrawRectangleLines(785, posicionY, 235, 30, SKYBLUE);

                DrawText(nombreEstado, 800, posicionY + 7, 16, WHITE);

                actual = actual->siguiente;

                posicionY += 38;
            }

            DrawText("H: OCULTAR PANEL", 785, 375, 14, LIGHTGRAY);
        }

        //  PAUSA 
        if (estadoActual == PAUSA)
        {
            DrawRectangle(
                0, 0,
                1080, 600,
                Fade(BLACK, 0.7f)
            );

            DrawText(
                "JUEGO EN PAUSA",
                350, 240,
                45,
                PINK
            );

            DrawText(
                "P: CONTINUAR",
                430, 320,
                25,
                WHITE
            );
            DrawText("R: VOLVER AL MENU (REINICIAR)", 340, 370, 25, WHITE);
        }

        EndDrawing();
    }

    //  LIBERAR RECURSOS 
    // Liberar los recursos del cielo antes de descargar el modelo
    liberarLista(coleccionables);
    UnloadShader(skybox.materials[0].shader);
    UnloadTexture(skybox.materials[0].maps[MATERIAL_MAP_CUBEMAP].texture);
    UnloadModel(skybox);
    UnloadShader(shaderCubemap);

    UnloadModel(terreno);
    UnloadTexture(patio);
    UnloadModel(modelo);
    UnloadModel(modeloLlave);
    UnloadModel(modeloArbol);
    UnloadModel(modeloArbol2);
    DescargarVillano(&villano);
    UnloadShader(shaderIluminacion);
    liberarPila(&historialEstados);
    liberarCola(&colaCinematica);
    liberarArbol(arbolVillano);

    CloseWindow();
    return 0;
}

//  CONVERSIÓN DE PANORÁMICA A CUBEMAP 
static TextureCubemap GenTextureCubemap(Shader shader, Texture2D panorama, int size, int format)
{
    TextureCubemap cubemap = { 0 };

    rlDisableBackfaceCulling();

    // Preparar el framebuffer y la textura que guardará las caras del cubemap
    unsigned int rbo = rlLoadTextureDepth(size, size, true);
    cubemap.id = rlLoadTextureCubemap(0, size, format, 1);

    unsigned int fbo = rlLoadFramebuffer();
    rlFramebufferAttach(fbo, rbo, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER, 0);
    rlFramebufferAttach(fbo, cubemap.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_CUBEMAP_POSITIVE_X, 0);

    // Comprobar que el framebuffer se haya creado correctamente
    if (rlFramebufferComplete(fbo)) TraceLog(LOG_INFO, "FBO: [ID %i] Framebuffer object created successfully", fbo);

    // Utilizar el shader para convertir la imagen panorámica en las seis caras del cubemap
    rlEnableShader(shader.id);

    // Matriz de proyección que se utiliza para dibujar cada cara
    Matrix matFboProjection = MatrixPerspective(90.0*DEG2RAD, 1.0, rlGetCullDistanceNear(), rlGetCullDistanceFar());
    rlSetUniformMatrix(shader.locs[SHADER_LOC_MATRIX_PROJECTION], matFboProjection);

    // Cada matriz indica hacia dónde debe mirar la cámara para dibujar una cara del cubemap
    Matrix fboViews[6] = {
        MatrixLookAt((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){  1.0f,  0.0f,  0.0f }, (Vector3){ 0.0f, -1.0f,  0.0f }),
        MatrixLookAt((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){ -1.0f,  0.0f,  0.0f }, (Vector3){ 0.0f, -1.0f,  0.0f }),
        MatrixLookAt((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){  0.0f,  1.0f,  0.0f }, (Vector3){ 0.0f,  0.0f,  1.0f }),
        MatrixLookAt((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){  0.0f, -1.0f,  0.0f }, (Vector3){ 0.0f,  0.0f, -1.0f }),
        MatrixLookAt((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){  0.0f,  0.0f,  1.0f }, (Vector3){ 0.0f, -1.0f,  0.0f }),
        MatrixLookAt((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){  0.0f,  0.0f, -1.0f }, (Vector3){ 0.0f, -1.0f,  0.0f })
    };

    rlViewport(0, 0, size, size);

    // Activar la textura panorámica para utilizarla durante el dibujo
    rlActiveTextureSlot(0);
    rlEnableTexture(panorama.id);

    for (int i = 0; i < 6; i++)
    {
        // Cambiar la vista para dibujar la cara correspondiente
        rlSetUniformMatrix(shader.locs[SHADER_LOC_MATRIX_VIEW], fboViews[i]);

        // Seleccionar la cara del cubemap donde se va a dibujar
        rlFramebufferAttach(fbo, cubemap.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_CUBEMAP_POSITIVE_X + i, 0);
        rlEnableFramebuffer(fbo);

        // Dibujar el cubo utilizando la textura panorámica
        rlClearScreenBuffers();
        rlLoadDrawCube();

        // Se conserva esta alternativa como referencia, pero no se utiliza porque no dio el resultado esperado
        //rlSetTexture(panorama.id);
        //rlClearScreenBuffers();
        //DrawCubeV(Vector3Zero(), Vector3One(), WHITE);
        //rlDrawRenderBatchActive();
    }

    // Liberar el framebuffer y dejar OpenGL en su estado habitual
    rlDisableShader();
    rlDisableTexture();
    rlDisableFramebuffer();
    rlUnloadFramebuffer(fbo);

    // Restaurar el tamaño original de la ventana
    rlViewport(0, 0, rlGetFramebufferWidth(), rlGetFramebufferHeight());
    rlEnableBackfaceCulling();

    cubemap.width = size;
    cubemap.height = size;
    cubemap.mipmaps = 1;
    cubemap.format = format;

    return cubemap;
}