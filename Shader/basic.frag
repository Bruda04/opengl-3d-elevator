#version 330 core
out vec4 FragColor;
in vec3 chNormal;  
in vec3 chFragPos;  
in vec2 chUV;
  

#define MAX_LIGHTS 30

uniform vec3 uLightPos[MAX_LIGHTS];
uniform vec3 uLightColor[MAX_LIGHTS];
uniform int uNumLights;  // Trenutni broj aktivnih svetala

uniform vec3 uViewPos; 
uniform bool uUseLighting;
uniform sampler2D uDiffMap1;

void main()
{    
    if (uUseLighting)
    {
        float ambientStrength = 0.2;
        vec3 ambient = ambientStrength * vec3(1.0);  // Beli ambient
        
        vec3 diffuse = vec3(0.0);
        vec3 specular = vec3(0.0);
        
        vec3 norm = normalize(chNormal);
        vec3 viewDir = normalize(uViewPos - chFragPos);
        
        // Prolaz kroz sva svetla
        for(int i = 0; i < uNumLights; i++)
        {
            vec3 lightDir = normalize(uLightPos[i] - chFragPos);
            
            // Diffuse
            float diff = max(dot(norm, lightDir), 0.0);
            
            // Attenuation
            float distance = length(uLightPos[i] - chFragPos);
            float attenuation = 1.0 / (1.0 + 0.2 * distance + 0.1* distance * distance);
            
            diffuse += diff * uLightColor[i] * attenuation;
            
            // Specular
            vec3 reflectDir = reflect(-lightDir, norm);  
            float spec = pow(max(dot(viewDir, reflectDir), 0.0), 8);
            specular += 0.2 * spec * uLightColor[i] * attenuation;
        }
        
        vec3 result = ambient + diffuse + specular;
        FragColor = texture(uDiffMap1, chUV) * vec4(result, 1.0);
    }
    else
    {
        FragColor = texture(uDiffMap1, chUV);
    }
}