#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <cmath>
#include <vector>

// ─── Shader Sources ────────────────────────────────────────────────────────────

const char* vertexShaderSource = R"(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aColor;

out vec3 ourColor;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);
    ourColor = aColor;
}
)";

const char* fragmentShaderSource = R"(
#version 330 core
in vec3 ourColor;
out vec4 FragColor;

void main()
{
    FragColor = vec4(ourColor, 1.0);
}
)";

// ─── Window Settings ───────────────────────────────────────────────────────────

const unsigned int SCR_WIDTH  = 800;
const unsigned int SCR_HEIGHT = 600;

// ─── Callback ──────────────────────────────────────────────────────────────────

void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
}

// ─── Shader Compilation Helper ─────────────────────────────────────────────────

unsigned int compileShader(unsigned int type, const char* source)
{
    unsigned int shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Shader compile error:\n" << infoLog << std::endl;
    }
    return shader;
}

unsigned int createShaderProgram()
{
    unsigned int vs = compileShader(GL_VERTEX_SHADER,   vertexShaderSource);
    unsigned int fs = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);

    unsigned int program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    int success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success)
    {
        char infoLog[512];
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        std::cerr << "Program link error:\n" << infoLog << std::endl;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);
    return program;
}

// ─── Hexagonal Prism Geometry ──────────────────────────────────────────────────
//
//  A hexagonal prism has:
//    - 6 side (rectangular) faces
//    - 1 top hexagon cap
//    - 1 bottom hexagon cap
//
//  We build each face as two triangles and assign a distinct colour per face.

void buildHexPrism(std::vector<float>& vertices, std::vector<unsigned int>& indices)
{
    const int   SIDES  = 6;
    const float RADIUS = 0.5f;
    const float HALF_H = 0.6f;   // half-height of the prism

    // Face colours  (R, G, B) — one per side face + top + bottom
    float faceColors[8][3] = {
        {1.0f, 0.3f, 0.3f},   // side 0  – red
        {0.3f, 1.0f, 0.3f},   // side 1  – green
        {0.3f, 0.3f, 1.0f},   // side 2  – blue
        {1.0f, 1.0f, 0.3f},   // side 3  – yellow
        {1.0f, 0.3f, 1.0f},   // side 4  – magenta
        {0.3f, 1.0f, 1.0f},   // side 5  – cyan
        {1.0f, 0.6f, 0.1f},   // top cap – orange
        {0.6f, 0.2f, 0.8f},   // bot cap – purple
    };

    // Helper: add one vertex (position + colour)
    auto addVertex = [&](float x, float y, float z, int colorIdx)
    {
        vertices.push_back(x);
        vertices.push_back(y);
        vertices.push_back(z);
        vertices.push_back(faceColors[colorIdx][0]);
        vertices.push_back(faceColors[colorIdx][1]);
        vertices.push_back(faceColors[colorIdx][2]);
    };

    unsigned int idx = 0;

    // ── Side faces ──────────────────────────────────────────────────────────────
    for (int i = 0; i < SIDES; ++i)
    {
        float a0 = (float)i       * glm::two_pi<float>() / SIDES;
        float a1 = (float)(i + 1) * glm::two_pi<float>() / SIDES;

        float x0 = RADIUS * cosf(a0),  z0 = RADIUS * sinf(a0);
        float x1 = RADIUS * cosf(a1),  z1 = RADIUS * sinf(a1);

        // 4 corners of the rectangular face
        addVertex(x0, -HALF_H, z0, i);  // bottom-left
        addVertex(x1, -HALF_H, z1, i);  // bottom-right
        addVertex(x1,  HALF_H, z1, i);  // top-right
        addVertex(x0,  HALF_H, z0, i);  // top-left

        // Two triangles per face
        indices.push_back(idx + 0);
        indices.push_back(idx + 1);
        indices.push_back(idx + 2);

        indices.push_back(idx + 0);
        indices.push_back(idx + 2);
        indices.push_back(idx + 3);

        idx += 4;
    }

    // ── Top cap ─────────────────────────────────────────────────────────────────
    unsigned int topCenter = idx;
    addVertex(0.0f, HALF_H, 0.0f, 6);   // centre vertex
    idx++;

    for (int i = 0; i < SIDES; ++i)
    {
        float a = (float)i * glm::two_pi<float>() / SIDES;
        addVertex(RADIUS * cosf(a), HALF_H, RADIUS * sinf(a), 6);
        idx++;
    }

    for (int i = 0; i < SIDES; ++i)
    {
        indices.push_back(topCenter);
        indices.push_back(topCenter + 1 + i);
        indices.push_back(topCenter + 1 + (i + 1) % SIDES);
    }

    // ── Bottom cap ───────────────────────────────────────────────────────────────
    unsigned int botCenter = idx;
    addVertex(0.0f, -HALF_H, 0.0f, 7);
    idx++;

    for (int i = 0; i < SIDES; ++i)
    {
        float a = (float)i * glm::two_pi<float>() / SIDES;
        addVertex(RADIUS * cosf(a), -HALF_H, RADIUS * sinf(a), 7);
        idx++;
    }

    for (int i = 0; i < SIDES; ++i)
    {
        // Wind opposite direction so the normal faces downward
        indices.push_back(botCenter);
        indices.push_back(botCenter + 1 + (i + 1) % SIDES);
        indices.push_back(botCenter + 1 + i);
    }
}

// ─── Main ──────────────────────────────────────────────────────────────────────

int main()
{
    // Init GLFW
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT,
                                          "Hexagonal Prism", nullptr, nullptr);
    if (!window)
    {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // Init GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "Failed to initialise GLAD\n";
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    // Build geometry
    std::vector<float>        vertices;
    std::vector<unsigned int> indices;
    buildHexPrism(vertices, indices);

    // GPU buffers
    unsigned int VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER,
                 vertices.size() * sizeof(float),
                 vertices.data(),
                 GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 indices.size() * sizeof(unsigned int),
                 indices.data(),
                 GL_STATIC_DRAW);

    // Stride: 6 floats per vertex (xyz + rgb)
    const int STRIDE = 6 * sizeof(float);

    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, STRIDE, (void*)0);
    glEnableVertexAttribArray(0);

    // Colour attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, STRIDE,
                          (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    // Shaders
    unsigned int shaderProgram = createShaderProgram();

    // Projection matrix (set once — doesn't change)
    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),
        (float)SCR_WIDTH / (float)SCR_HEIGHT,
        0.1f, 100.0f
    );

    // ── Render loop ────────────────────────────────────────────────────────────
    while (!glfwWindowShouldClose(window))
    {
        // ESC to quit
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        // ── Transformations ───────────────────────────────────────────────────
        float time = (float)glfwGetTime();

        // Model: spin on Y axis + gentle tilt on X axis
        glm::mat4 model = glm::mat4(1.0f);
        model = glm::rotate(model, time * glm::radians(60.0f),
                            glm::vec3(0.0f, 1.0f, 0.0f));   // Y rotation
        model = glm::rotate(model, glm::radians(15.0f),
                            glm::vec3(1.0f, 0.0f, 0.0f));   // fixed X tilt

        // View: pull camera back so the prism is fully visible
        glm::mat4 view = glm::translate(glm::mat4(1.0f),
                                        glm::vec3(0.0f, 0.0f, -2.5f));

        // Upload uniforms
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"),
                           1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"),
                           1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "projection"),
                           1, GL_FALSE, glm::value_ptr(projection));

        // Draw
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES,
                       (GLsizei)indices.size(),
                       GL_UNSIGNED_INT, 0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // Cleanup
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    return 0;
}
