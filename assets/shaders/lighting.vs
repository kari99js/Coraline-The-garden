#version 330

// Atributos que raylib envía por cada vértice
in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;
in vec4 vertexColor;

// Matrices que raylib envía automáticamente
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;

// Datos que pasan al fragment shader
out vec3 fragPosition;
out vec2 fragTexCoord;
out vec4 fragColor;
out vec3 fragNormal;

void main()
{
    // Posición del vértice en el mundo (sirve para calcular la luz)
    fragPosition = vec3(matModel * vec4(vertexPosition, 1.0));
    fragTexCoord = vertexTexCoord;
    fragColor = vertexColor;

    // Normal en el mundo (hacia dónde "mira" la superficie)
    fragNormal = normalize(vec3(matNormal * vec4(vertexNormal, 1.0)));

    gl_Position = mvp * vec4(vertexPosition, 1.0);
}
