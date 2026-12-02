#version 330 core
layout(location = 0) in vec3 position;

uniform mat4 u_Model;
uniform mat4 u_View;
uniform mat4 u_Proj;
out vec3 worldNormal;

void main() {
    worldNormal = mat3(transpose(inverse(u_Model))) * position;
    gl_Position = u_Proj * u_View * u_Model * vec4(position, 1.0);
}
