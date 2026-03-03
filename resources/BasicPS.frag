#version 450 core

layout(location = 0) in vec3 vNormal;
layout(location = 1) in vec3 vWorldPos;
layout(location = 2) in vec3 vColor;

layout(location = 0) out vec4 FragColor;

layout(std140, binding = 0) uniform qt3d_render_view_uniforms {
    mat4 viewMatrix;
    mat4 projectionMatrix;
    mat4 uncorrectedProjectionMatrix;
    mat4 clipCorrectionMatrix;
    mat4 viewProjectionMatrix;
    mat4 inverseViewMatrix;
    mat4 inverseProjectionMatrix;
    mat4 inverseViewProjectionMatrix;
    mat4 viewportMatrix;
    mat4 inverseViewportMatrix;
    vec4 textureTransformMatrix;
    vec3 eyePosition;
    float aspectRatio;
    float gamma;
    float exposure;
    float time;
    float yUpInNDC;
    float yUpInFBO;
};

layout(std140, binding = 2) uniform light_uniforms {
    vec3 u_lightColor;
    float pad0;
    vec3 u_lightPos;
    float pad1;
};

void main()
{
    vec3 norm = normalize(vNormal);
    vec3 lightDir = normalize(u_lightPos - vWorldPos);

    float ambientStrength = 0.2;
    vec3 ambient = ambientStrength * u_lightColor;

    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * u_lightColor;

    vec3 viewDir = normalize(eyePosition - vWorldPos);
    vec3 reflectDir = reflect(-lightDir, norm);

    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular = spec * u_lightColor;

    vec3 finalLight = ambient + diffuse + specular;

    FragColor = vec4(finalLight * vColor, 1.0);
}