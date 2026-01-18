#version 410 core
out vec4 fColor;
in vec3 fTexCoords;
uniform samplerCube skybox;
void main() {    
    fColor = texture(skybox, fTexCoords);
}