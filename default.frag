#version 330 core

uniform bool useTexture;
uniform sampler2D texture1;
uniform vec3 wireframeColor;

in vec2 TexCoord;
out vec4 FragColor;

void main()
{
    if (useTexture)
    {
        FragColor = texture(texture1, TexCoord);
    }
    else
    {
        FragColor = vec4(wireframeColor, 1.0);
    }
}