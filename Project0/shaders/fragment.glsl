// Versão GLSL 3.30 (OpenGL 3.3 Core)
#version 330 core

// Entradas interpoladas vindas do vertex shader
in vec2 TexCoord;           // Coordenadas UV do fragmento
in vec3 Normal;             // Normal do fragmento em world space
in vec3 FragPos;            // Posição do fragmento em world space
in vec4 FragPosLightSpace;  // Posição no espaço da luz (para sombras)

// Saída: cor final do fragmento (RGBA)
out vec4 FragColor;

// Texturas (samplers)
uniform sampler2D tex;       // Textura difusa do objeto
uniform sampler2D shadowMap; // Shadow map (textura de profundidade)

// Flags de configuração
uniform int useTexture;  // 1 = usar textura, 0 = usar cor sólida
uniform int noLighting;  // 1 = sem iluminação (fullbright), 0 = com iluminação

// Propriedades do material e iluminação
uniform vec3 objectColor;  // Cor sólida do objeto (se não tiver textura)
uniform vec3 lightPos;     // Posição da luz em world space
uniform vec3 viewPos;      // Posição da câmara em world space
uniform vec3 lightColor;   // Cor da luz (RGB)

// Calcula valor de sombra para o fragmento (0.0 = sem sombra, 0.5 = sombra total)
// Versão simples sem PCF
float ShadowCalculation(vec4 fragPosLightSpace) {
    // Divide por w para obter coordenadas NDC (-1 a 1)
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    // Transforma de NDC (-1 a 1) para coordenadas de textura (0 a 1)
    projCoords = projCoords * 0.5 + 0.5;
    
    // Profundidade mais próxima registada no shadow map
    float closestDepth = texture(shadowMap, projCoords.xy).r;
    // Profundidade atual do fragmento
    float currentDepth = projCoords.z;
    
    // Bias fixo para evitar shadow acne
    float bias = 0.005;
    
    // Calcula sombra (sem PCF, versão simples)
    float shadow = 0.0;
    // Só calcula sombra se fragmento estiver dentro do frustum da luz
    if (projCoords.x >= 0.0 && projCoords.x <= 1.0 && projCoords.y >= 0.0 && projCoords.y <= 1.0)
        // Se fragmento está mais longe que profundidade guardada, está em sombra
        shadow = currentDepth - bias > closestDepth ? 0.5 : 0.0;
    
    return shadow;
}

void main() {
    // Obtém cor base do objeto (textura ou cor sólida)
    vec3 color = objectColor;
    if (useTexture == 1) color = texture(tex, TexCoord).rgb;
    
    // Normaliza vetores para cálculos de iluminação
    vec3 norm = normalize(Normal);                    // Normal da superfície
    vec3 lightDir = normalize(lightPos - FragPos);    // Direção fragmento -> luz
    vec3 viewDir = normalize(viewPos - FragPos);      // Direção fragmento -> câmara
    
    // Componente Ambiente: iluminação constante base (10%)
    vec3 ambient = 0.1 * lightColor;
    
    // Componente Difusa (Lambert): superfícies perpendiculares à luz são mais brilhantes
    float diff = max(dot(norm, lightDir), 0.0);  // Produto escalar (cosseno do ângulo)
    vec3 diffuse = diff * lightColor;
    
    // Componente Especular (Phong): reflexos brilhantes em superfícies lisas
    vec3 reflectDir = reflect(-lightDir, norm);  // Direção de reflexão perfeita
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);  // Shininess = 32
    vec3 specular = spec * lightColor;  // Intensidade especular total
    
    // Calcula valor de sombra (0.0 = sem sombra, 0.5 = sombra máxima)
    float shadow = ShadowCalculation(FragPosLightSpace);
    
    // Combina todas as componentes de iluminação
    // Ambiente sempre presente, difusa e especular afetadas por sombras
    vec3 lighting = (ambient + (1.0 - shadow) * (diffuse + specular));
    // Se noLighting ativo, usa iluminação total (sem sombras/shading)
    if (noLighting == 1) lighting = vec3(1.0);
    
    // Multiplica cor base pela iluminação final
    vec3 result = color * lighting;
    // Saída com alpha = 1.0 (opaco)
    FragColor = vec4(result, 1.0);
}
