// #shader vertex
// #version 330 core

// layout(location = 0) in vec3 position;
// layout(location = 1) in vec3 color;

// out vec3 v_Color;

// uniform mat4 u_MVP;

// void main()
// {
//     gl_Position = u_MVP * vec4(position, 1.0);
//     v_Color = color;
// }

// #shader fragment
// #version 330 core

// layout(location = 0) out vec4 color;

// in vec3 v_Color;

// void main()
// {
//     color = vec4(v_Color, 1.0);
// }

// terrain.shader (GLSL shader)

#shader vertex
#version 330 core
layout (location = 0) in vec3 aPos;

// uniform mat4 model;
// uniform mat4 view;
// uniform mat4 projection;
uniform mat4 u_MVP;

out float Height;

void main()
{
    gl_Position = u_MVP * vec4(aPos, 1.0);
    Height = aPos.y; // Pass the height to the fragment shader
}

#shader fragment
#version 330 core
out vec4 FragColor;

in float Height;

uniform int displayGrayscale;

void main()
{
    if (displayGrayscale == 1) {
        // Grayscale mode - use height for intensity
        float normalizedHeight = clamp((Height + 16.0) / 64.0, 0.0, 1.0);
        FragColor = vec4(normalizedHeight, normalizedHeight, normalizedHeight, 1.0);
    } else {
        // Color mode - use height-based coloring
        float normalizedHeight = clamp((Height + 16.0) / 64.0, 0.0, 1.0);
        
        // Water to snow gradient
        if (normalizedHeight < 0.3) {
            // Deep blue to light blue (water)
            FragColor = vec4(0.0, 0.2 + normalizedHeight, 0.5 + normalizedHeight * 0.5, 1.0);
        } else if (normalizedHeight < 0.6) {
            // Blue-green to green (vegetation)
            FragColor = vec4(normalizedHeight - 0.3, 0.3 + normalizedHeight * 0.5, 0.7 - normalizedHeight * 0.5, 1.0);
        } else {
            // Green to white (mountains/snow)
            FragColor = vec4(0.3 + normalizedHeight * 0.7, 0.6 + normalizedHeight * 0.4, 0.2 + normalizedHeight * 0.8, 1.0);
        }
    }
}