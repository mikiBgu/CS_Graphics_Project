#shader vertex
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in float aAge;

uniform mat4 u_ViewProj;
uniform float u_MaxAge;

out float vAlpha;

void main()
{
    gl_Position = u_ViewProj * vec4(aPos, 1.0);
    vAlpha = 1.0 - clamp(aAge / u_MaxAge, 0.0, 1.0);
}

#shader fragment
#version 330 core
in float vAlpha;
out vec4 FragColor;

void main()
{
    FragColor = vec4(1.0, 0.0, 0.0, vAlpha); // Red trail with fading alpha
}
