#version 330 core

uniform sampler2D u_diffuse;

in vec2 TexCoord;

out vec4 FragColor;

void main() {
    // FragColor = vec4(0.5, 0.25, 1.0, 1.0);
    // FragColor = vec4(1.0, 1.0, 1.0, 1.0);
    FragColor = texture(u_diffuse, TexCoord);
}
