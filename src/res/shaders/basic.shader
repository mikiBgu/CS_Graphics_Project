#shader vertex
#version 330
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;   // New: Per-vertex color
layout(location = 2) in vec2 texCoord;

out vec2 v_TexCoord;
out vec3 v_Color;  // Pass color to fragment shader

uniform mat4 u_MVP;
uniform mat4 u_ModelMatrix;

void main() {
    gl_Position = u_MVP * u_ModelMatrix * vec4(position, 1.0);
    v_TexCoord = texCoord;
    v_Color = color;  // Pass vertex color to fragment shader
}


#shader fragment
#version 330
layout(location = 0) out vec4 FragColor;

in vec2 v_TexCoord;
in vec3 v_Color;  // Received from vertex shader

uniform sampler2D u_Texture;
uniform bool u_UseTexture; // New: Flag to switch between color and texture

void main() {
    if (u_UseTexture) {
        FragColor = texture(u_Texture, v_TexCoord);
    } else {
        FragColor = vec4(v_Color, 1.0);  // Use solid color
    }
}
