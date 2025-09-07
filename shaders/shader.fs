#version 330 core

out vec4 FragColor;
in float n;
in float diff;
in vec2 texCoord;

uniform float time;

uniform sampler2D grassTex;
uniform sampler2D rockTex;
uniform sampler2D snowTex;
uniform sampler2D waterTex;
         
void main()
{    
    //float intensity = 0.5 + 0.5 * n;
    // Use the noise value to influence the color
    //FragColor = vec4(vec3(intensity), 1.0);
    //FragColor = vec4(0.1, 0.5, 0.8, 1.0);

    vec4 color;

    if (n <= 0.1) {
        vec2 animatedTex = texCoord + vec2(time * 0.05, time * 0.01);
        color = texture(waterTex, animatedTex);
    }
    else if (n < 0.45) {
        color = texture(grassTex, texCoord);
    }
    else if (n < 0.7) {
        color = texture(rockTex, texCoord);
    }
    else {
        color = texture(snowTex, texCoord);
    }

    vec3 diffuse = diff * vec3(0.8);
    vec3 fcolor = color.rgb * (vec3(0.3) + diffuse);
    FragColor = vec4(fcolor, color.a);

}