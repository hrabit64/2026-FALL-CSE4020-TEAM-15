#version 330 core

const int MAX_SPOT_LIGHTS = 4;

struct SpotLight {
    vec3 position;
    vec3 direction;
    vec3 color;
    float intensity;
    float innerCutoff;
    float outerCutoff;
    float constantAttenuation;
    float linearAttenuation;
    float quadraticAttenuation;
    int enabled;
};

uniform SpotLight spotLights[MAX_SPOT_LIGHTS];
uniform int spotLightCount;
uniform vec3 viewPosition;
uniform vec3 objectColor;          // MTL Kd
uniform vec3 materialSpecular;     // MTL Ks
uniform float materialShininess;   // MTL Ns
uniform sampler2D diffuseTexture;  // MTL map_Kd
uniform bool useTexture;
uniform vec3 textureTint;
uniform sampler2D metallicTexture; // Extended MTL map_Pm (linear)
uniform sampler2D roughnessTexture;// Extended MTL map_Pr (linear)
uniform sampler2D aoTexture;       // Extended MTL map_AO (linear)
uniform bool useMetallicTexture;
uniform bool useRoughnessTexture;
uniform bool useAoTexture;
uniform bool packedOrmTexture;
uniform bool unlit;
uniform vec3 unlitColor;
uniform float opacity;
uniform sampler2DArray shadowMaps;
uniform mat4 lightSpaceMatrices[MAX_SPOT_LIGHTS];
uniform bool shadowsEnabled;
uniform float shadowBias;
uniform float pcfRadius;
uniform int shadingMode;
uniform float metallic;
uniform float roughness;

in vec3 fragmentPosition;
in vec3 normal;
in vec2 texCoord;

out vec4 fragmentColor;

float shadowFactor(int index, vec3 surfaceNormal, vec3 lightDirection) {
    if (!shadowsEnabled) return 0.0;
    vec4 position = lightSpaceMatrices[index] * vec4(fragmentPosition, 1.0);
    vec3 projected = position.xyz / max(position.w, 0.0001);
    projected = projected * 0.5 + 0.5;
    if (projected.z < 0.0 || projected.z > 1.0 || projected.x < 0.0 || projected.x > 1.0 || projected.y < 0.0 || projected.y > 1.0) return 0.0;
    float bias = max(shadowBias * (1.0 - max(dot(surfaceNormal, lightDirection), 0.0)), shadowBias * 0.2);
    vec2 texel = 1.0 / vec2(textureSize(shadowMaps, 0).xy);
    float blocked = 0.0;
    for (int x=-1; x<=1; ++x) for (int y=-1; y<=1; ++y) { float depth = texture(shadowMaps, vec3(projected.xy + vec2(x,y) * texel * pcfRadius, index)).r; blocked += projected.z - bias > depth ? 1.0 : 0.0; }
    return blocked / 9.0;
}
float distributionGGX(vec3 N, vec3 H, float r) { float a=r*r, a2=a*a, n=max(dot(N,H),0.0), n2=n*n; return a2 / max(3.14159265 * (n2*(a2-1.0)+1.0)*(n2*(a2-1.0)+1.0), 0.0001); }
float geometrySchlickGGX(float n, float r) { float k=(r+1.0)*(r+1.0)/8.0; return n/max(n*(1.0-k)+k,0.0001); }
float geometrySmith(vec3 N, vec3 V, vec3 L, float r) { return geometrySchlickGGX(max(dot(N,V),0.0),r)*geometrySchlickGGX(max(dot(N,L),0.0),r); }
vec3 fresnelSchlick(float c, vec3 f0) { return f0 + (1.0-f0)*pow(1.0-c,5.0); }

void main()
{
    if (unlit) {
        fragmentColor = vec4(unlitColor, opacity);
        return;
    }

    vec3 sampledAlbedo = useTexture ? texture(diffuseTexture, texCoord).rgb * textureTint : objectColor;
    // New interior-kit base colours are sRGB. The original assets retain the
    // legacy Phong path, while Direct Lighting PBR works in linear space.
    vec3 albedo = shadingMode == 1 ? pow(max(sampledAlbedo, vec3(0.0)), vec3(2.2)) : sampledAlbedo;
    vec3 orm = packedOrmTexture ? texture(metallicTexture, texCoord).rgb : vec3(1.0);
    float pbrMetallic = clamp(metallic * (useMetallicTexture ? (packedOrmTexture ? orm.b : texture(metallicTexture, texCoord).r) : 1.0), 0.0, 1.0);
    float pbrRoughness = clamp(roughness * (useRoughnessTexture ? (packedOrmTexture ? orm.g : texture(roughnessTexture, texCoord).r) : 1.0), 0.04, 1.0);
    float ambientOcclusion = useAoTexture ? texture(aoTexture, texCoord).r : 1.0;
    // Direct Lighting PBR has no IBL. Keep the fallback ambient restrained so
    // walls do not wash out and the spotlight contribution remains legible.
    vec3 lighting = albedo * (shadingMode == 1 ? 0.06 * ambientOcclusion : 0.12);
    vec3 surfaceNormal = normalize(normal);
    vec3 viewDirection = normalize(viewPosition - fragmentPosition);

    for (int index = 0; index < spotLightCount; ++index) {
        SpotLight light = spotLights[index];
        if (light.enabled == 0)
            continue;

        vec3 lightVector = light.position - fragmentPosition;
        float distanceToLight = length(lightVector);
        vec3 lightDirection = lightVector / max(distanceToLight, 0.0001);
        float coneAngle = dot(lightDirection, normalize(-light.direction));
        float edgeRange = max(light.innerCutoff - light.outerCutoff, 0.0001);
        float coneIntensity = clamp((coneAngle - light.outerCutoff) / edgeRange, 0.0, 1.0);
        float attenuation = 1.0 / (light.constantAttenuation + light.linearAttenuation * distanceToLight +
                                   light.quadraticAttenuation * distanceToLight * distanceToLight);
        float diffuseAmount = max(dot(surfaceNormal, lightDirection), 0.0);
        vec3 reflectedDirection = reflect(-lightDirection, surfaceNormal);
        float specularAmount = pow(max(dot(viewDirection, reflectedDirection), 0.0), max(materialShininess, 1.0));
        float shadow = shadowFactor(index, surfaceNormal, lightDirection);
        vec3 radiance = light.color * light.intensity * coneIntensity * attenuation;
        if (shadingMode == 0) {
            vec3 diffuse = albedo * diffuseAmount;
            vec3 specular = materialSpecular * specularAmount;
            lighting += (diffuse + specular) * radiance * (1.0-shadow);
        } else {
            vec3 halfVector=normalize(viewDirection+lightDirection), f0=mix(vec3(0.04),albedo,pbrMetallic);
            vec3 F=fresnelSchlick(max(dot(halfVector,viewDirection),0.0),f0);
            vec3 specular=distributionGGX(surfaceNormal,halfVector,pbrRoughness)*geometrySmith(surfaceNormal,viewDirection,lightDirection,pbrRoughness)*F/max(4.0*max(dot(surfaceNormal,viewDirection),0.0)*diffuseAmount,0.0001);
            vec3 diffuse=(1.0-F)*(1.0-pbrMetallic)*albedo/3.14159265;
            lighting += (diffuse + specular) * radiance * diffuseAmount * (1.0-shadow);
        }
    }

    fragmentColor = vec4(shadingMode == 1 ? pow(max(lighting, vec3(0.0)), vec3(1.0 / 2.2)) : lighting, 1.0);
}
