// --------- res/shaders/basic.shader ---------

#shader vertex
#version 330 core

layout(location = 0) in vec3 aPos;
uniform mat4 u_MVP;
out float Height;

void main() {
    gl_Position = u_MVP * vec4(aPos, 1.0);
    Height = aPos.y;
}

#shader fragment
#version 330 core

in float Height;
out vec4 FragColor;

// 0 = terrain shading; 1 = flat-color for markers/lines
uniform int mode;
uniform int displayGrayscale;
uniform vec4 u_Color;

void main() {
    if (mode == 1) {
        // Flat-color pass for cubes/lines
        FragColor = u_Color;
        return;
    }

    // Terrain shading pass
    float normalizedHeight = clamp((Height + 16.0) / 64.0, 0.0, 1.0);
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
