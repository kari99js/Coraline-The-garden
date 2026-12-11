#version 330

// Datos que vienen del vertex shader
in vec3 fragPosition;
in vec2 fragTexCoord;
in vec4 fragColor;
in vec3 fragNormal;

// Textura y color del material
uniform sampler2D texture0;
uniform vec4 colDiffuse;

// Posición de la cámara
uniform vec3 viewPos;

// Luz ambiental y luz de la luna
uniform vec3 ambientColor;
uniform vec3 lightDirection;
uniform vec3 lightColor;

// Luces puntuales (villano, linterna de Coraline, esfera/llave, destello)
#define NUM_LUCES 4
uniform vec3 pointLightPos[NUM_LUCES];
uniform vec3 pointLightCol[NUM_LUCES];

// Niebla
uniform vec3 fogColor;
uniform float fogDensity;

uniform vec4 material;   // ambiente, difuso, especular, brillo

out vec4 finalColor;

void main()
{
    // Color base: textura x color del material
    vec4 texel = texture(texture0, fragTexCoord);
    vec3 colorBase = texel.rgb * colDiffuse.rgb * fragColor.rgb;

    vec3 normal = normalize(fragNormal);
    vec3 direccionVista = normalize(viewPos - fragPosition);

    // Se empieza con la luz ambiental
    vec3 luz = ambientColor * material.x;
    vec3 brillo = vec3(0.0);

    //  Luz de la luna 
    vec3 haciaLuna = normalize(-lightDirection);
    float difusaLuna = max(dot(normal, haciaLuna), 0.0);
    luz += lightColor * difusaLuna;

    if (difusaLuna > 0.0)
    {
        vec3 mitad = normalize(haciaLuna + direccionVista);
        brillo += lightColor * pow(max(dot(normal, mitad), 0.0), material.w) * 0.25;
    }

    //  Luces puntuales 
    for (int i = 0; i < NUM_LUCES; i++)
    {
        vec3 haciaLuz = pointLightPos[i] - fragPosition;
        float distancia = length(haciaLuz);
        haciaLuz = normalize(haciaLuz);

        // Mientras más lejos, más débil
        float atenuacion = 1.0 / (1.0 + 0.14 * distancia + 0.07 * distancia * distancia);

        float difusa = max(dot(normal, haciaLuz), 0.0);
        luz += pointLightCol[i] * difusa * atenuacion;

        if (difusa > 0.0)
        {
            vec3 mitad = normalize(haciaLuz + direccionVista);
            brillo += pointLightCol[i] * pow(max(dot(normal, mitad), 0.0), material.w) * 0.2 * atenuacion;
        }
    }

    //  Luz de borde: un contorno azulado suave, da ambiente nocturno 
    float borde = pow(1.0 - max(dot(normal, direccionVista), 0.0), 3.0);
    vec3 luzBorde = vec3(0.12, 0.16, 0.35) * borde * 0.6;

    // Resultado de la iluminación
    vec3 resultado = colorBase * (ambientColor * material.x + (luz - ambientColor * material.x) * material.y)
                   + brillo * material.z + luzBorde;

    //  Niebla: lo lejano se funde con el color de la noche 
    float distanciaCamara = length(viewPos - fragPosition);
    float factorNiebla = exp(-distanciaCamara * fogDensity);
    factorNiebla = clamp(factorNiebla, 0.0, 1.0);
    resultado = mix(fogColor, resultado, factorNiebla);

    finalColor = vec4(resultado, texel.a * colDiffuse.a);
}