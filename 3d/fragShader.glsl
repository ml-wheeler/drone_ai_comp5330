#version 330 core
layout(location = 0) out vec4 colour;

uniform vec3 u_Colour;
uniform bool u_UseLighting;
in vec3 worldNormal;

void main() {
    float diffuse = 0.0;
    if (u_UseLighting) {
        vec3 lightDirection = normalize(vec3(-0.4, 1.0, 0.3));
        diffuse = max(dot(normalize(worldNormal), lightDirection), 0.0);
    }
    float lighting = u_UseLighting ? 0.2 + 0.8 * diffuse : 1.0;
    colour = vec4(u_Colour * lighting, 1.0);
}
