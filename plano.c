#include "raylib.h"
#include <stdio.h>
#include "raymath.h"
#include <math.h>
#include "rlgl.h"
#define GLSL_VERSION 330


typedef enum {
    MENU,
    CINEMATICA,
    EXPLORACION,
    COMBATE,
    PAUSA,
    VICTORIA,
    DERROTA
} estadojuego;

// Generar cubemap desde una imagen panorámica
static TextureCubemap GenTextureCubemap(
    Shader shader,
    Texture2D panorama,
    int size,
    int format
);

int main(void)
{
    // suavizado de bordes 
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    // Crear ventana
    InitWindow(1080, 600, "Coraline");

    
    // SISTEMA DE ESTADOS DEL JUEGO
    estadojuego estadoActual = MENU;
    // Opcion seleccionada en el menu
    int opcionMenu = 0;
    // Vida del personaje
    int vidaCoraline = 100;
    // Objetos recolectados
    int objetosRecolectados = 0;

    

    Vector3 posicioncoraline = {0.0f, 0.0f, 0.0f};
    float velocidad = 7.0f;          //unidades por segundo
    float velocidadsalto = 0.0f;
    float gravedad = 18.0f;
    float Fsalto = 10.0f;
    float rotacioncoraline = 0.0f;
    float correccionModelo = 0.0f;   //  fórmula nueva del ángulo, el modelo (que mira a +Z) no necesita 180

    int aire = 0;

    // Control de cámara orbital
    float angulocamara = 0.0f;
    float sensibilidad = 0.003f;
    float inclinacionCamara = 0.7f;
    float distanciaCamara = 6.0f;

    // Configurar camara
    Camera3D camara = {0};
    camara.position = (Vector3){0.0f, 3.0f, 6.0f}; //donde esta la camara
    camara.target = posicioncoraline;//(Vector3){0.0f, 2.0f, 0.0f}; // a donde esta mirando
    camara.up = (Vector3){0.0f, 1.0f, 0.0f}; //dirección vertical de la camara
    camara.fovy = 60.0f; //amplitud del campo de visión

    camara.projection = CAMERA_PERSPECTIVE;

    //cargar el modelado 3d de coraline
    Model modelo = LoadModel("modelos/coraline_jones.glb");

    //cargar textura del suelo del patio
    Texture2D patio = LoadTexture("texturas/sueloplano.png");

    // mejorar la calidad de la textura del suelo
    GenTextureMipmaps(&patio);                          // genera versiones reducidas (evita parpadeo a lo lejos)
    SetTextureFilter(patio, TEXTURE_FILTER_ANISOTROPIC_16X); // se ve nítida incluso en ángulos rasantes
    SetTextureWrap(patio, TEXTURE_WRAP_REPEAT);         
    DisableCursor(); //ocultar el cursor del mouse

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

    //plano
    float tamanoTerreno = 80.0f;
    Mesh plano = GenMeshPlane(tamanoTerreno, tamanoTerreno, 1, 1);
        // Repetir textura sobre el terreno
    // 20 repeticiones (cada cuadro mide 4 unidades) para que no se vea tan pequeña y borrosa
    // menos = textura más grande
    float repeticiones = 20.0f;
    for (int i = 0; i < plano.vertexCount * 2; i++)
    {
        plano.texcoords[i] *= repeticiones;
    }
    //modelo
    Model terreno = LoadModelFromMesh(plano);

    //cargar textura al plano
    terreno.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = patio;
    //movimientos personaje
    SetTargetFPS(100);

    // MODELADO DEL CIELO
    // Cargar modelo del cielo
    Mesh cuboCielo = GenMeshCube(1.0f, 1.0f, 1.0f);
    Model skybox = LoadModelFromMesh(cuboCielo);

    // Cargar shader del Skybox
    skybox.materials[0].shader = LoadShader(
        "shaders/glsl330/skybox.vs",
        "shaders/glsl330/skybox.fs"
    );

    // Configurar shader del cielo
    SetShaderValue(
        skybox.materials[0].shader,
        GetShaderLocation(skybox.materials[0].shader, "environmentMap"),
        (int[]){ MATERIAL_MAP_CUBEMAP },
        SHADER_UNIFORM_INT
    );

    SetShaderValue(
        skybox.materials[0].shader,
        GetShaderLocation(skybox.materials[0].shader, "doGamma"),
        (int[]){ 0 },
        SHADER_UNIFORM_INT
    );

    SetShaderValue(
        skybox.materials[0].shader,
        GetShaderLocation(skybox.materials[0].shader, "vflipped"),
        (int[]){ 1 },
        SHADER_UNIFORM_INT
    );

    // Cargar shader para convertir la panorámica
    Shader shaderCubemap = LoadShader(
        "shaders/glsl330/cubemap.vs",
        "shaders/glsl330/cubemap.fs"
    );

    SetShaderValue(
        shaderCubemap,
        GetShaderLocation(shaderCubemap, "equirectangularMap"),
        (int[]){ 0 },
        SHADER_UNIFORM_INT
    );

    // Cargar imagen panorámica
    Texture2D panorama = LoadTexture("texturas/cielo.png");
    SetTextureFilter(panorama, TEXTURE_FILTER_BILINEAR); //filtrado suave al convertir la panorámica

    // Convertir panorama a cubemap
    skybox.materials[0].maps[MATERIAL_MAP_CUBEMAP].texture =
        GenTextureCubemap(
            shaderCubemap,
            panorama,
            1024,
            PIXELFORMAT_UNCOMPRESSED_R8G8B8A8
        );

    // Liberar imagen original, ya tenemos el cubemap
    UnloadTexture(panorama);

    // Bucle principal
    while (!WindowShouldClose())
    {
        float tiempo = GetFrameTime();

        // CONTROL DEL MENU
            if (estadoActual == MENU)
            {
                if (IsKeyPressed(KEY_DOWN))
                    opcionMenu++;    
                if (IsKeyPressed(KEY_UP))
                    opcionMenu--;
                // Limitar las opciones disponibles
                if (opcionMenu < 0)
                    opcionMenu = 1;

                if (opcionMenu > 1)
                    opcionMenu = 0;
                // Seleccionar opcion
                if (IsKeyPressed(KEY_ENTER))
                {
                    if (opcionMenu == 0)
                        estadoActual = EXPLORACION;
                    else if (opcionMenu == 1)
                        break;
                }
            }

            // PAUSAR EL JUEGO
            if (estadoActual == EXPLORACION &&
                IsKeyPressed(KEY_P))
            {
                estadoActual = PAUSA;
            }

            // REANUDAR EL JUEGO
            else if (estadoActual == PAUSA &&
                    IsKeyPressed(KEY_P))
            {
                estadoActual = EXPLORACION;
            }

            // ACTUALIZAR MOVIMIENTO SOLAMENTE DURANTE LA EXPLORACION
                if (estadoActual == EXPLORACION)
                {
                // Obtener movimiento del mouse
                Vector2 mouse = GetMouseDelta();

                // Rotación horizontal y vertical
                angulocamara += mouse.x * sensibilidad;
                inclinacionCamara -= mouse.y * sensibilidad; 

                // Limitar inclinación para evitar vueltas completas
                if (inclinacionCamara < 0.1f)
                    inclinacionCamara = 0.1f;

                if (inclinacionCamara > 1.2f)
                    inclinacionCamara = 1.2f;

       // Movimiento del personaje

        Vector3 movimiento = {0.0f, 0.0f, 0.0f};

        // Direcciones según las teclas
        if (IsKeyDown(KEY_W))
            movimiento.z += 1.0f;

        if (IsKeyDown(KEY_S))
            movimiento.z -= 1.0f;

        if (IsKeyDown(KEY_A))
            movimiento.x -= 1.0f;

        if (IsKeyDown(KEY_D))
            movimiento.x += 1.0f;


        //  ejes de la cámara proyectados en el suelo (omnidireccional)
        Vector3 adelante = { sinf(angulocamara), 0.0f, -cosf(angulocamara) };
        Vector3 derecha  = { cosf(angulocamara), 0.0f,  sinf(angulocamara) };

        // Actualizar posición y rotación
        if (Vector3Length(movimiento) > 0.0f) {

            // Normalizar para evitar que avance más rápido en diagonal
            movimiento = Vector3Normalize(movimiento);

            // dirección final en el mundo según hacia dónde mira la cámara
            Vector3 direccion = {
                adelante.x * movimiento.z + derecha.x * movimiento.x,
                0.0f,
                adelante.z * movimiento.z + derecha.z * movimiento.x
            };

            posicioncoraline.x += direccion.x * velocidad * tiempo; // CORREGIDO: se multiplica por el tiempo
            posicioncoraline.z += direccion.z * velocidad * tiempo;

            // Girar a Coraline hacia la dirección del movimiento
            rotacioncoraline = atan2f(direccion.x, direccion.z) * RAD2DEG;
        }

        // evitar que Coraline se salga del terreno
        float limite = tamanoTerreno / 2.0f - 0.5f;
        posicioncoraline.x = Clamp(posicioncoraline.x, -limite, limite);
        posicioncoraline.z = Clamp(posicioncoraline.z, -limite, limite);

        // Salto del personaje
        if (IsKeyPressed(KEY_SPACE) && aire == 0)
        {
            velocidadsalto = Fsalto;
            aire = 1;
        }

        if (aire == 1)
        {
            posicioncoraline.y += velocidadsalto * tiempo;

            velocidadsalto -= gravedad * tiempo;

            // Cuando toca el suelo
            if (posicioncoraline.y <= 0.0f)
            {
                posicioncoraline.y = 0.0f;
                velocidadsalto = 0.0f;
                aire = 0;
            }
        }

        // Actualizar cámara orbital

        // Punto que observa la cámara
        Vector3 objetivoCamara = {
            posicioncoraline.x,
            posicioncoraline.y + 1.0f,
            posicioncoraline.z
        };

        // Calcular posición orbital de la cámara
        camara.position.x = objetivoCamara.x -
            sinf(angulocamara) * cosf(inclinacionCamara) * distanciaCamara;

        camara.position.y = objetivoCamara.y +
            sinf(inclinacionCamara) * distanciaCamara;

        camara.position.z = objetivoCamara.z +
            cosf(angulocamara) * cosf(inclinacionCamara) * distanciaCamara;

        // Orientar cámara hacia Coraline
        camara.target = objetivoCamara;
    }
        BeginDrawing();

        ClearBackground(BLUE);

        // Activar el espacio 3D
        BeginMode3D(camara);

        // Dibujar cielo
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

        // Terreno
        DrawModel(terreno, (Vector3){0.0f, 0.0f, 0.0f}, 1.0f, WHITE);

        DrawModelEx(
            modelo,
            posicioncoraline,
            (Vector3){0.0f, 1.0f, 0.0f},
            rotacioncoraline + correccionModelo,
            (Vector3){1.0f, 1.0f, 1.0f},
            WHITE
        );

        EndMode3D();


        // INTERFAZ DEL VIDEOJUEGO

        // MENU PRINCIPAL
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

            DrawText(
                opcionMenu == 0 ? "> INICIAR PARTIDA" : "  INICIAR PARTIDA",
                410, 330,
                25,
                opcionMenu == 0 ? PINK : WHITE
            );

            DrawText(
                opcionMenu == 1 ? "> SALIR" : "  SALIR",
                410, 390,
                25,
                opcionMenu == 1 ? PINK : WHITE
            );

            DrawText(
                "USA LAS FLECHAS Y ENTER",
                390, 500,
                20,
                LIGHTGRAY
            );
        }

        // HUD DURANTE LA PARTIDA
        if (estadoActual == EXPLORACION ||
            estadoActual == COMBATE ||
            estadoActual == PAUSA)
        {
            // Fondo de la barra de vida
            DrawRectangle(20, 20, 204, 25, BLACK);

            // Vida actual
            DrawRectangle(
                22, 22,
                vidaCoraline * 2,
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
                    objetosRecolectados
                ),
                20, 85,
                14,
                WHITE
            );

            DrawText(
                "WASD: MOVER | ESPACIO: SALTAR | P: PAUSA",
                20, 560,
                15,
                WHITE
            );
        }

        // PANTALLA DE PAUSA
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
        }

        EndDrawing();
    }

    // se liberan los recursos del cielo antes de descargar el modelo
    UnloadShader(skybox.materials[0].shader);
    UnloadTexture(skybox.materials[0].maps[MATERIAL_MAP_CUBEMAP].texture);
    UnloadModel(skybox);
    UnloadShader(shaderCubemap);

    UnloadModel(terreno);
    UnloadTexture(patio);
    UnloadModel(modelo);
    CloseWindow();

    return 0;
}

static TextureCubemap GenTextureCubemap(Shader shader, Texture2D panorama, int size, int format)
{
    TextureCubemap cubemap = { 0 };

    rlDisableBackfaceCulling();     // Disable backface culling to render inside the cube

    // STEP 1: Setup framebuffer
    //------------------------------------------------------------------------------------------
    unsigned int rbo = rlLoadTextureDepth(size, size, true);
    cubemap.id = rlLoadTextureCubemap(0, size, format, 1);

    unsigned int fbo = rlLoadFramebuffer();
    rlFramebufferAttach(fbo, rbo, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER, 0);
    rlFramebufferAttach(fbo, cubemap.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_CUBEMAP_POSITIVE_X, 0);

    // Check if framebuffer is complete with attachments (valid)
    if (rlFramebufferComplete(fbo)) TraceLog(LOG_INFO, "FBO: [ID %i] Framebuffer object created successfully", fbo);
    //------------------------------------------------------------------------------------------

    // STEP 2: Draw to framebuffer
    //------------------------------------------------------------------------------------------
    // NOTE: Shader is used to convert HDR equirectangular environment map to cubemap equivalent (6 faces)
    rlEnableShader(shader.id);

    // Define projection matrix and send it to shader
    Matrix matFboProjection = MatrixPerspective(90.0*DEG2RAD, 1.0, rlGetCullDistanceNear(), rlGetCullDistanceFar());
    rlSetUniformMatrix(shader.locs[SHADER_LOC_MATRIX_PROJECTION], matFboProjection);

    // Define view matrix for every side of the cubemap
    Matrix fboViews[6] = {
        MatrixLookAt((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){  1.0f,  0.0f,  0.0f }, (Vector3){ 0.0f, -1.0f,  0.0f }),
        MatrixLookAt((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){ -1.0f,  0.0f,  0.0f }, (Vector3){ 0.0f, -1.0f,  0.0f }),
        MatrixLookAt((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){  0.0f,  1.0f,  0.0f }, (Vector3){ 0.0f,  0.0f,  1.0f }),
        MatrixLookAt((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){  0.0f, -1.0f,  0.0f }, (Vector3){ 0.0f,  0.0f, -1.0f }),
        MatrixLookAt((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){  0.0f,  0.0f,  1.0f }, (Vector3){ 0.0f, -1.0f,  0.0f }),
        MatrixLookAt((Vector3){ 0.0f, 0.0f, 0.0f }, (Vector3){  0.0f,  0.0f, -1.0f }, (Vector3){ 0.0f, -1.0f,  0.0f })
    };

    rlViewport(0, 0, size, size);   // Set viewport to current fbo dimensions

    // Activate and enable texture for drawing to cubemap faces
    rlActiveTextureSlot(0);
    rlEnableTexture(panorama.id);

    for (int i = 0; i < 6; i++)
    {
        // Set the view matrix for the current cube face
        rlSetUniformMatrix(shader.locs[SHADER_LOC_MATRIX_VIEW], fboViews[i]);

        // Select the current cubemap face attachment for the fbo
        // WARNING: This function by default enables->attach->disables fbo!!!
        rlFramebufferAttach(fbo, cubemap.id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_CUBEMAP_POSITIVE_X + i, 0);
        rlEnableFramebuffer(fbo);

        // Load and draw a cube, it uses the current enabled texture
        rlClearScreenBuffers();
        rlLoadDrawCube();

        // ALTERNATIVE: Try to use internal batch system to draw the cube instead of rlLoadDrawCube
        // for some reason this method does not work, maybe due to cube triangles definition? normals pointing out?
        // TODO: Investigate this issue...
        //rlSetTexture(panorama.id); // WARNING: It must be called after enabling current framebuffer if using internal batch system!
        //rlClearScreenBuffers();
        //DrawCubeV(Vector3Zero(), Vector3One(), WHITE);
        //rlDrawRenderBatchActive();
    }
    //------------------------------------------------------------------------------------------

    // STEP 3: Unload framebuffer and reset state
    //------------------------------------------------------------------------------------------
    rlDisableShader();          // Unbind shader
    rlDisableTexture();         // Unbind texture
    rlDisableFramebuffer();     // Unbind framebuffer
    rlUnloadFramebuffer(fbo);   // Unload framebuffer (and automatically attached depth texture/renderbuffer)

    // Reset viewport dimensions to default
    rlViewport(0, 0, rlGetFramebufferWidth(), rlGetFramebufferHeight());
    rlEnableBackfaceCulling();
    //------------------------------------------------------------------------------------------

    cubemap.width = size;
    cubemap.height = size;
    cubemap.mipmaps = 1;
    cubemap.format = format;

    return cubemap;
}