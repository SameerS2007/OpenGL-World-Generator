#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <noise/OpenSimplex2S.hpp>
#include <shader/shader_s.h>
#include <glm/glm.hpp>
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include <text/stb_easy_font.h>

#define STB_IMAGE_IMPLEMENTATION
#include <textures/stb_image.h>

float yaw = 0.0f;
float pitch = 0.0f;
bool dragging = false;
double lastX, lastY;
float seed = 0.0f;

std::string inputText;
bool typed = false;

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        if (action == GLFW_PRESS) {
            dragging = true;
            glfwGetCursorPos(window, &lastX, &lastY);
        } else if (action == GLFW_RELEASE) {
            dragging = false;
        }
    }   
}

void cursor_position_callback(GLFWwindow* window, double xpos, double ypos) {
    if (dragging) {
        float offsetX = xpos - lastX;
        float offsetY = ypos - lastY;

        float sensitivity = 0.5;
        yaw -= offsetX * sensitivity;
        pitch -= offsetY * sensitivity;
        lastX = xpos;
        lastY = ypos;
    }
}

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    
    int initSize = 12;
    int maxSize = initSize + 6; //6 is the amount of additional letters
    
    if(action == GLFW_PRESS || action == GLFW_REPEAT) {
        if(key >= GLFW_KEY_0 && key <= GLFW_KEY_9) {
            if (inputText.size() < maxSize) {
                inputText += char('0' + (key - GLFW_KEY_0));
                typed = true;
            } 
        } else if(key == GLFW_KEY_BACKSPACE && inputText.size() > initSize) {
            inputText.pop_back();
            typed = true;
        } else if (key == GLFW_KEY_ENTER && inputText.size() > initSize) {
            seed = std::stof(inputText.substr(initSize));
            inputText = inputText.substr(0, initSize);
            typed = true;
        }
    }
}


// Callback for window resizing
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

glm::vec3 sphericalToCartesian(float radius, float theta, float phi) {
    return glm::vec3(
        radius * sin(theta) * cos(phi),
        radius * cos(theta),
        radius * sin(theta) * sin(phi)
    );
}


std::vector<float> draw(float radius, float x, float y, std::vector<unsigned int>& indices) {
    const int res = 70;
    std::vector<float> vertices;

    for (float i = 0; i <= res; ++i) {
        float t1 = i / res * 3.1415926f;
        float t2 = (i + 1) / res * 3.1415926f;
        for (float j = 0; j <= res; ++j) {
            float p1 = j / res * 2.0f * 3.1415926f;
            float p2 = (j + 1) / res * 2.0f * 3.1415926f;
            glm::vec3 v1 = sphericalToCartesian(radius, t1, p1);
            glm::vec3 v2 = sphericalToCartesian(radius, t1, p2);
            glm::vec3 v3 = sphericalToCartesian(radius, t2, p1);
            glm::vec3 v4 = sphericalToCartesian(radius, t2, p2);

            float scale = 5.0f;

            //texture coords
            float u1 = j / (float)res * scale;
            float vtex1 = i / (float)res * scale;
            float u2 = (j+1) / (float)res * scale;
            float vtex2 = (i+1) / (float)res * scale;

            vertices.insert(vertices.end(), {v1.x, v1.y, v1.z, u1, vtex1});
            vertices.insert(vertices.end(), {v2.x, v2.y, v2.z, u2, vtex1});
            vertices.insert(vertices.end(), {v3.x, v3.y, v3.z, u1, vtex2});
            vertices.insert(vertices.end(), {v4.x, v4.y, v4.z, u2, vtex2});

            //sets up the EBO triangles
            unsigned int base = vertices.size()/5 - 4;

            indices.insert(indices.end(), {base,base + 1, base + 2, base + 1, base + 3, base + 2});
        }
    }

    return vertices;
}

unsigned int loadTexture(const char* path) {
    unsigned int textureId;
    glGenTextures(1, &textureId);

    int width, height, nrChannels;
    unsigned char* data = stbi_load(path, &width, &height, &nrChannels, 0);

    if (data) {
        glBindTexture(GL_TEXTURE_2D, textureId);

        GLenum format;
        if (nrChannels == 1) format = GL_RED;
        else if (nrChannels == 3) format = GL_RGB;
        else if (nrChannels == 4) format = GL_RGBA;

        glTexImage2D(GL_TEXTURE_2D,0,format,width,height,0,format, GL_UNSIGNED_BYTE, data);
        
        glGenerateMipmap(GL_TEXTURE_2D);
        
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);	
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    } else {
        std::cout << "Failed to load texture: " << path << std::endl;
        stbi_image_free(data);
    }

    return textureId;
}

int changeTextSetup(std::string str, std::vector<float>& textVertices, int winWidth, int winHeight) {
    unsigned char color[4] = { 255, 255, 0, 255 }; // RGBA
    char buffer[999999]; 
    int text = stb_easy_font_print(0.0, 0.0, (char*)str.c_str(), color, buffer, sizeof(buffer));

    textVertices.clear();

    float* f = (float*)buffer;

   for (int i = 0; i < text; i++) {
        float* v0 = f + i*4*4;
        float* v1 = v0 + 4;
        float* v2 = v0 + 8;
        float* v3 = v0 + 12;

        // Tri 1
        textVertices.push_back(v0[0]); textVertices.push_back(v0[1]);
        textVertices.push_back(v1[0]); textVertices.push_back(v1[1]);
        textVertices.push_back(v2[0]); textVertices.push_back(v2[1]);

        // Tri 2
        textVertices.push_back(v0[0]); textVertices.push_back(v0[1]);
        textVertices.push_back(v2[0]); textVertices.push_back(v2[1]);
        textVertices.push_back(v3[0]); textVertices.push_back(v3[1]);
    }

    for (int i = 0; i < textVertices.size(); i += 2) {
        float x = textVertices[i] * 3.0 + 10.0;
        float y = textVertices[i+1] * 3.0 + 10.0;

        // Convert from pixel coords to OpenGL NDC (-1..1)
        x = (x / winWidth) * 2.0f - 1.0f;
        y = 1.0f - (y / winHeight) * 2.0f; // flip y-axis

        textVertices[i] = x;
        textVertices[i+1] = y;
    }

    return text;
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    int winWidth = 800;
    int winHeight = 800;

    GLFWwindow* window = glfwCreateWindow(winWidth, winHeight, "OpenGL Window", nullptr, nullptr);
    if (window == nullptr) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    glEnable(GL_CULL_FACE);
    glFrontFace(GL_CW);
    glCullFace(GL_BACK);

    glEnable(GL_DEPTH_TEST);

    stbi_set_flip_vertically_on_load(true);

    GLuint64 grassText = loadTexture("zgrass.png");
    GLuint64 rocksText = loadTexture("zrocks.png");
    GLuint64 snowText = loadTexture("zsnow.png");
    GLuint64 waterText = loadTexture("zwater.jpg");


    float radius = 0.7f;

    std::vector<unsigned int> indices;

    std::vector<float> vertices = draw(radius,0,0, indices);
    float* verticesData = vertices.data();
    unsigned int* indicesData = indices.data();

    Shader shader("shaders/shader.vs", "shaders/shader.fs");

    Shader shaderSpace("shaders/shaderSpace.vs", "shaders/shaderSpace.fs");

    Shader shaderText("shaders/textShader.vs", "shaders/textShader.fs");

    unsigned int VBO, VAO, EBO;
    glGenBuffers(1, &VBO);

    glGenVertexArrays(1, &VAO);
    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), verticesData, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);  

    glVertexAttribPointer(1,2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);

    glGenBuffers(1, &EBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indicesData, GL_DYNAMIC_DRAW);

    float angle = 0;

    std::vector<float> vertices2 = {
        -1.0f, 1.0f,
        1.0f, -1.0f,
        -1.0f, -1.0f,

        -1.0f, 1.0f,
        1.0f, 1.0f,
        1.0f, -1.0f
    };

    unsigned int VBO2, VAO2;
    glGenBuffers(1, &VBO2);

    glGenVertexArrays(1, &VAO2);
    glBindVertexArray(VAO2);
    glBindBuffer(GL_ARRAY_BUFFER, VBO2);
    glBufferData(GL_ARRAY_BUFFER, vertices2.size() * sizeof(float), vertices2.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);     

    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_position_callback);
    glfwSetKeyCallback(window, key_callback);

    unsigned int VBOtext, VAOtext;
    glGenBuffers(1, &VBOtext);


    glGenVertexArrays(1, &VAOtext);

    glBindVertexArray(VAOtext);
    glBindBuffer(GL_ARRAY_BUFFER, VBOtext);

    std::vector<float> textVertices;
    
    inputText = "Input Seed: ";

    int size = changeTextSetup(inputText, textVertices, winWidth, winHeight);
    
    glBufferData(GL_ARRAY_BUFFER, textVertices.size() * sizeof(float), textVertices.data(), GL_DYNAMIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0); 
    glEnableVertexAttribArray(0);

    while(!glfwWindowShouldClose(window)) {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (typed) {
            glBindBuffer(GL_ARRAY_BUFFER, VBOtext);
            size = changeTextSetup(inputText, textVertices, winWidth, winHeight);
            glBufferData(GL_ARRAY_BUFFER, textVertices.size() * sizeof(float), textVertices.data(), GL_DYNAMIC_DRAW);
            typed = false;
        }

        shaderSpace.use();
        shaderSpace.setBool("isText", false);
        glBindVertexArray(VAO2);
        glDisable(GL_DEPTH_TEST);
        glDrawArrays(GL_TRIANGLES, 0, 6);

        shaderText.use();
        glBindVertexArray(VAOtext);
        glDrawArrays(GL_TRIANGLES, 0, size * 6);
        glBindVertexArray(VAO);
        glEnable(GL_DEPTH_TEST);

        glm::mat4 model = glm::mat4(1.0f);
        model = glm::rotate(model, glm::radians(pitch), glm::vec3(1,0,0));
        model = glm::rotate(model, glm::radians(yaw), glm::vec3(0,1,0));

        shader.use();
        shader.setFloat("seed", seed);
        shader.setFloat("time", glfwGetTime()); // Set frequency uniform
        shader.setFloat("rotation", angle);
        shader.setFloat("radius", radius);
        shader.setMat4("roM", model);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, grassText);
        shader.setInt("grassTex", 0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, rocksText);
        shader.setInt("rockTex", 1);

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, snowText);    
        shader.setInt("snowTex", 2);

        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D, waterText);
        shader.setInt("waterTex", 3);
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
        angle += 0.005;
    }

    glfwTerminate();
    return 0;
}
