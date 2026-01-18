#version 410 core

in vec3 fPosition;
in vec3 fNormal;
in vec2 fTexCoords;
in vec4 fPosLightSpace; // din vertex pt shadow mapping

out vec4 fColor;

// Matrici
uniform mat4 model;
uniform mat4 view;
uniform mat3 normalMatrix;

// Lumina Directionala 
uniform vec3 lightDir;
uniform vec3 lightColor;

// Lumina Punctuala
uniform vec3 lightPos;
uniform vec3 pointLightColor;

// Parametri Spotlight masina
uniform vec3 viewPos; 
uniform vec3 spotLightPos;
uniform vec3 spotLightDir;
uniform vec3 spotLightColor;
uniform float spotLightCutoff;      // cosinusul unghiului interior
uniform float spotLightOuterCutoff; // cosinusul unghiului exterior (pt soft edges)
uniform float spotLightConstant;
uniform float spotLightLinear;
uniform float spotLightQuadratic;

uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform sampler2D shadowMap; //pt shad map

uniform float fogDensity; //pt ceata

//pt masina ca nu are texturi
uniform vec3 diffuseColor;
uniform int useTexture;  //daca = 1 folosesti textura , daca = 0 ii pui o culoare

// functia pt ceata
float computeFog(vec3 posEye)
{
    float dist = length(posEye);
    float fogFactor = exp(-pow(dist * fogDensity, 2));
    return clamp(fogFactor, 0.0, 1.0);
}

float computeShadow() { //verifica daca un pixel e luminat direct de soare sau e in umbra
    vec3 projCoords = fPosLightSpace.xyz / fPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
   
    if (projCoords.z > 1.0) return 0.0;

    //calculam BIAS
    vec3 normal = normalize(fNormal);
    vec3 lightDirN = normalize(lightDir);
    float bias = max(0.005 * (1.0 - dot(normal, lightDirN)), 0.0005); 

    //calculam PCF (pt netezire umbre)
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    
    // esantionam o zona de 3x3 in jurul pixelului curent
    for(int x = -1; x <= 1; ++x) {
        for(int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r; 
            // comp adancimea cu bias-ul ajustat
            shadow += projCoords.z - bias > pcfDepth ? 1.0 : 0.0;        
        }    
    }
    
    // facem media celor 9 esantioane pentru a netezi marginile
    return shadow / 9.0;
}

//calculul luminii punctuale
vec3 computePointLight(vec4 fPosEye, vec3 normalEye, vec3 viewDir) {
    vec4 lightPosEye = view * vec4(lightPos, 1.0);
    vec3 lightDirN = normalize(lightPosEye.xyz - fPosEye.xyz);
    
    // Ambient
    vec3 ambient = 0.1 * pointLightColor;
    // Diffuse
    vec3 diffuse = max(dot(normalEye, lightDirN), 0.0) * pointLightColor;
    // Specular
    vec3 reflectDir = reflect(-lightDirN, normalEye);
    float specCoeff = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular = 0.5 * specCoeff * pointLightColor;
    
    // Atenuarea luminii cu distanta
    float dist = length(lightPosEye.xyz - fPosEye.xyz);
    float attenuation = 1.0 / (1.0 + 0.1 * dist + 0.05 * (dist * dist));
    
    return (ambient + diffuse + specular) * attenuation;
}

void main() 
{
    // 1.determinam culoarea de baza, textura sau kd
    vec4 texColor = texture(diffuseTexture, fTexCoords);
    vec3 baseColor;
    if (useTexture == 1) {
        baseColor = texColor.rgb;
    } else {
        baseColor = diffuseColor; 
    }
    vec4 fPosEye = view * model * vec4(fPosition, 1.0);
    vec3 normalEye = normalize(normalMatrix * fNormal);
    vec3 viewDir = normalize(-fPosEye.xyz);
    vec3 normalWorld = normalize(fNormal);
    vec3 viewDirWorld = normalize(viewPos - fPosition); 

    float shadow = computeShadow();

    // lumina directionala (soarele)
    vec3 lightDirN = normalize((view * vec4(lightDir, 0.0)).xyz);
    vec3 ambientDir = 0.2 * lightColor;
    vec3 diffuseDir = max(dot(normalEye, lightDirN), 0.0) * lightColor;
    vec3 reflectDir = reflect(-lightDirN, normalEye);
    float specCoeff = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specularDir = 0.5 * specCoeff * lightColor;
    vec3 specTex = (useTexture == 1) ? texture(specularTexture, fTexCoords).rgb : vec3(1.0);
    vec3 dirLightResult = (ambientDir * baseColor) + (1.0 - shadow) * (diffuseDir * baseColor + specularDir * specTex);

    //lumina punctuala / DRONA
    vec3 pointLightResult = computePointLight(fPosEye, normalEye, viewDir) * baseColor;

    //lumina masina
    //folosim eye space pentru a urmari masina
    vec3 lightDirSpot = normalize(spotLightPos - fPosEye.xyz);
    float distance = length(spotLightPos - fPosEye.xyz);
    float theta = dot(lightDirSpot, normalize(-spotLightDir)); 
    float attenuation = 1.0 / (spotLightConstant + spotLightLinear * distance + spotLightQuadratic * (distance * distance));
    float epsilon = spotLightCutoff - spotLightOuterCutoff;
    float intensity = clamp((theta - spotLightOuterCutoff) / epsilon, 0.0, 1.0);

    //difuza
    float diffSpot = max(dot(normalEye, lightDirSpot), 0.0);
    vec3 diffuseSpotResult = diffSpot * spotLightColor;

    //speculara
    vec3 reflectDirSpot = reflect(-lightDirSpot, normalEye);
    float specCoeffSpot = pow(max(dot(viewDir, reflectDirSpot), 0.0), 32.0);
    vec3 specularSpotResult = 0.5 * specCoeffSpot * spotLightColor;

    //formula finala pentru faruri masina (am combinat tot)
    vec3 spotLightResult = attenuation * intensity * (diffuseSpotResult * baseColor + specularSpotResult * specTex);

    //REZULTATUL CULORII FINALE
    vec3 color = min(dirLightResult + pointLightResult + spotLightResult, 1.0);  //min e masura de siguranta = clamping

    //ceata
    float fogFactor = computeFog(fPosEye.xyz);
    vec3 fogColor = vec3(0.4f, 0.4f, 0.4f); 
    
    //REZULTATUL CEATA
    fColor = vec4(mix(fogColor, color, fogFactor), 1.0);
}