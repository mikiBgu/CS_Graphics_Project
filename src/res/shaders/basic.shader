// --------- res/shaders/basic.shader ---------

#shader vertex
#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTexCoord;

uniform mat4 u_MVP;
out vec2 TexCoord;
out float Height;
out vec3 WorldPos;  // Add world position output

void main() {
    gl_Position = u_MVP * vec4(aPos, 1.0);
    TexCoord = aTexCoord;
    Height = aPos.y;
    WorldPos = aPos;  // Pass world position to fragment shader
}

#shader fragment
#version 330 core

in vec2 TexCoord;
in float Height;
in vec3 WorldPos;  // Add world position input
out vec4 FragColor;

// 0 = terrain shading; 1 = flat-color for markers/lines; 2 = color picking mode
uniform int mode;
uniform int displayGrayscale;
uniform vec4 u_Color;
uniform sampler2D u_Texture;

void main() {
    if (mode == 1) {
        // Flat-color pass for cubes/lines
        FragColor = u_Color;
        return;
    } else if (mode == 2) {
        // Color picking mode - output unique colors based on position
        // Convert world position to normalized color
        vec3 normalizedPos = (WorldPos + vec3(1000.0)) / 2000.0;  // Normalize to 0-1 range
        FragColor = vec4(normalizedPos, 1.0);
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
