#version 330 core

out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;

uniform vec3 materialColor;
uniform vec3 emissiveColor;
uniform float materialAlpha;
uniform sampler2D diffuseMap;
uniform bool hasTexture;

uniform vec3 lightColor;
uniform vec3 lightPos;
uniform vec3 viewDirection;

void main()
{
    vec3 baseColor = materialColor;
    if (hasTexture)
        baseColor *= texture(diffuseMap, TexCoord).rgb;

    // 1. Ambient lighting
    float ambientStrength = 0.25;
    vec3 ambient = ambientStrength * lightColor;

    // 2. Diffuse lighting
    vec3 norm = normalize(Normal);
    vec3 lightDir = normalize(lightPos - FragPos);

    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;

    // 3. Specular lighting
    float specularStrength = 0.5;

    vec3 viewDir = normalize(viewDirection);
    vec3 reflectDir = reflect(-lightDir, norm);

    float spec = 0.0;

    if (diff > 0.0)
        spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);

    vec3 specular = specularStrength * spec * lightColor;

    // 4. Complete Phong lighting model (+ optional emissive)
    vec3 result = (ambient + diffuse) * baseColor
                  + specular
                  + emissiveColor;

    FragColor = vec4(result, materialAlpha);
}