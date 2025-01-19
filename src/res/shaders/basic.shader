#shader vertex
#version 330
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;   // New: Per-vertex color
layout(location = 2) in vec2 texCoord;

out vec2 v_TexCoord;
out vec4 v_Color;  // Pass color to fragment shader

uniform mat4 u_MVP;
uniform mat4 u_ModelMatrix;

void main() {
    gl_Position = u_MVP * u_ModelMatrix * vec4(position, 1.0);
    v_TexCoord = texCoord;
    v_Color = vec4(color, 1.0);  // Pass vertex color to fragment shader
}


#shader fragment
#version 330
layout(location = 0) out vec4 FragColor;

in vec2 v_TexCoord;
in vec4 v_Color;  // Received from vertex shader

uniform sampler2D u_Texture;

void main() {
    FragColor = texture(u_Texture, v_TexCoord) * v_Color;
}
