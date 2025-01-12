#shader vertex
#version 330
layout(location = 0) in vec3 position;
layout(location = 2) in vec2 texCoord;

out vec2 v_TexCoord;

uniform mat4 u_MVP;          // Projection * View * Model
uniform mat4 u_ModelMatrix;  // Individual cube transformation

void main() {
    gl_Position = u_MVP * u_ModelMatrix * vec4(position, 1.0);
    v_TexCoord = texCoord;
}

#shader fragment
#version 330
layout(location = 0) out vec4 FragColor;

in vec2 v_TexCoord;
uniform sampler2D u_Texture;

void main() {
    FragColor = texture(u_Texture, v_TexCoord);
}