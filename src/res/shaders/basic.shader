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

// 0 = terrain shading; 1 = flat-color for markers/lines; 2 = color picking mode; 3 = calculated view
uniform int mode;
uniform int displayGrayscale;
uniform vec4 u_Color;
uniform sampler2D u_Texture;

// Lighting uniforms (directional light)
uniform vec3 u_LightDir;      // Direction FROM light TOWARDS scene (will be normalized)
uniform vec3 u_LightColor;    // RGB intensity of the light
uniform vec3 u_AmbientColor;  // Ambient term

void main() {
    if (mode == 1) {
        // Flat-color pass for cubes/lines
        FragColor = u_Color;
        return;
    }
    else if (mode == 2) {
        // Color picking mode - output unique colors based on position
        vec3 normalizedPos = (WorldPos + vec3(1000.0)) / 2000.0;
        FragColor = vec4(normalizedPos, 1.0);
        return;
    }
    else if (mode == 3) {
        // Calculated view mode - create a wireframe-like effect
        float gridSize = 50.0;  // Size of the grid cells
        float lineWidth = 0.02;  // Width of the grid lines
        
        // Create grid pattern
        vec2 grid = fract(WorldPos.xz / gridSize);
        float gridLines = step(grid.x, lineWidth) + step(grid.y, lineWidth);
        
        // Mix between wireframe and terrain color
        vec4 terrainColor = vec4(0.0, 1.0, 0.0, 0.5);  // Semi-transparent green
        vec4 wireframeColor = vec4(1.0, 1.0, 1.0, 0.8);  // Semi-transparent white lines
        
        FragColor = mix(terrainColor, wireframeColor, gridLines);
        return;
    }
    else if (mode == 4) {
        // Textured sprite/quad
        vec4 tex = texture(u_Texture, TexCoord);
        FragColor = tex * u_Color;
        return;
    }

    // Normalize height to 0-1 range based on actual terrain height range



    float normalizedHeight = (WorldPos.y + 32.0) / 200.0;  // Adjust to match DEM height range



    
    normalizedHeight = clamp(normalizedHeight, 0.0, 1.0);  // Ensure we stay in 0-1 range
    
    if (displayGrayscale == 1) {
        FragColor = vec4(normalizedHeight);
    } else {
        // Four-zone terrain coloring: blue valleys -> green lowlands -> brown mountains -> white peaks
        vec3 baseColor;
        if (normalizedHeight < 0.2) {
            float t = normalizedHeight / 0.2;
            baseColor = vec3(0.0, 0.0, 0.4 + 0.3 * t);
        } else if (normalizedHeight < 0.4) {
            float t = (normalizedHeight - 0.2) / 0.2;
            baseColor = vec3(0.0, 0.3 + 0.4 * t, 0.7 - 0.3 * t);
        } else if (normalizedHeight < 0.7) {
            float t = (normalizedHeight - 0.4) / 0.3;
            baseColor = vec3(0.3 + 0.3 * t, 0.7 - 0.4 * t, 0.4 - 0.2 * t);
        } else {
            float t = (normalizedHeight - 0.7) / 0.3;
            baseColor = vec3(0.6 + 0.4 * t, 0.3 + 0.7 * t, 0.2 + 0.8 * t);
        }

        // Compute per-fragment normal from derivatives of world position
        vec3 dPosdx = dFdx(WorldPos);
        vec3 dPosdy = dFdy(WorldPos);
        vec3 N = normalize(cross(dPosdx, dPosdy));
        vec3 L = normalize(u_LightDir);

        float NdotL = max(dot(N, -L), 0.0); // light dir points from light to scene
        vec3 lighting = u_AmbientColor + u_LightColor * NdotL;
        vec3 shaded = baseColor * lighting;
        FragColor = vec4(clamp(shaded, 0.0, 1.0), 1.0);
    }
}
