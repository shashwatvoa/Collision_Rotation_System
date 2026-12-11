#version 330 core

uniform bool useTexture;
uniform sampler2D texture1;

in vec2 TexCoord;
out vec4 FragColor;

void main()
{
        FragColor = texture(texture1, TexCoord);
}