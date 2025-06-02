// --------- res/shaders/basic.shader ---------

#shader vertex
#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTexCoord;

uniform mat4 u_MVP;
out vec2 TexCoord;
out float Height;

void main() {
    gl_Position = u_MVP * vec4(aPos, 1.0);
    TexCoord = aTexCoord;
    Height = aPos.y;
}

#shader fragment
#version 330 core

in vec2 TexCoord;
in float Height;
out vec4 FragColor;

// 0 = terrain shading; 1 = flat-color for markers/lines
uniform int mode;
uniform int displayGrayscale;
uniform vec4 u_Color;
uniform sampler2D u_Texture;

void main() {
    if (mode == 1) {
        // Flat-color pass for cubes/lines
        FragColor = u_Color;
        return;
    }

    // Use texture coordinates to determine height
    float normalizedHeight = TexCoord.y;  // Use V coordinate as height
    
    if (displayGrayscale == 1) {
        FragColor = vec4(normalizedHeight);
    } else {
        if (normalizedHeight < 0.3) {
            FragColor = vec4(0.0, 0.2 + normalizedHeight, 0.5 + normalizedHeight * 0.5, 1.0);
        } else if (normalizedHeight < 0.6) {
            FragColor = vec4(normalizedHeight - 0.3, 0.3 + normalizedHeight * 0.5, 0.7 - normalizedHeight * 0.5, 1.0);
        } else {
            FragColor = vec4(0.3 + normalizedHeight * 0.7, 0.6 + normalizedHeight * 0.4, 0.2 + normalizedHeight * 0.8, 1.0);
        }
    }
}
