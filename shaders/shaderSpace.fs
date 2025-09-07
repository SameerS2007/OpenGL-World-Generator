#version 330 core

out vec4 FragColor;
in vec2 hashC;

float hash(vec2 p) {
    return fract(sin(dot(p ,vec2(12.9898,78.233))) * 43758.5453);
}

void main() {
    if (hashC.x < -0.2f && hashC.y > 0.9f) FragColor = vec4(0.7, 0.7, 0.7, 1.0);
    else {
        float brightness = step(0.998, hash(hashC));
        FragColor = vec4(vec3(brightness), 1.0);
    }
}