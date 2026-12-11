#include <math.h>
#include <GL/glut.h>
#include <GL/glu.h>

#define TEX_WIDTH 128
#define TEX_HEIGHT 128

static GLuint tex_rostro3D_id;


static int limitar255(float v){
	if (v < 0.0f) return 0;
	if (v > 255.0f) return 255;
	return (int)v;
}

/* Piel palida de porcelana, ligero rubor en las mejillas
   y sombras grisaceas alrededor de los ojos */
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