Coraline: The Garden

Descripción
Coraline: The Garden es un videojuego desarrollado en lenguaje C utilizando la biblioteca Raylib. El jugador puede explorar un escenario, recoger llaves y enfrentarse a diferentes desafíos dentro del juego.

 1. Clonar el repositorio

Para descargar el proyecto desde GitHub, abre una terminal y escribe:

bash
git clone (https://github.com/kari99js/Coraline-The-garden.git)


Después, entra a la carpeta del proyecto:

bash
cd Coraline


 2. Dependencias

Para ejecutar el proyecto se necesitan los siguientes programas y herramientas:

- Lenguaje C: utilizado para desarrollar el videojuego.
- Raylib: biblioteca utilizada para crear gráficos, ventanas, modelos 3D y controles.
- GCC: compilador utilizado para generar el ejecutable.
- OpenGL: necesario para el funcionamiento gráfico del juego.


 3. Compilación y ejecución

Una vez instaladas las dependencias, se debe compilar el código fuente utilizando GCC.

Los archivos principales del proyecto son:

- "principal.c"
- "estructuras.c"
- "villano/villano.c"

Después de compilar, se genera un archivo ejecutable que permite iniciar el videojuego


4. Controles del juego

Menú principal
- Flecha arriba y abajo: moverse por las opciones.
- Enter: seleccionar una opción.

Exploración
- W: avanzar.
- A: moverse a la izquierda.
- S: retroceder.
- D: moverse a la derecha.
- Espacio: saltar.
- E: recoger llaves.
- Mouse: controlar la cámara.

Otros controles
- P: pausar o reanudar.
- R: reiniciar.
- H: mostrar el panel de información.
- C: cambiar la cámara.
- M: mostrar el grafo.

 5. Recomendaciones

- No eliminar ni cambiar de lugar la carpeta assets.
- Mantener los archivos .c y .h del proyecto.
- Tener instalada la biblioteca Raylib antes de compilar.
- Ejecutar el juego desde la estructura de carpetas del proyecto para evitar problemas al cargar modelos, texturas y shaders.


Proyecto: Coraline: The Garden  
Lenguaje: C  
Biblioteca gráfica: Raylib