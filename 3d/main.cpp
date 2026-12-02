#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

#define HEIGHT 720
#define WIDTH 1280

int g_width = WIDTH;
int g_height = HEIGHT;

float dt = 0.0f;

bool mouseLook = false;
float mouseSensitivity = 0.1f;


class Camera {
    public:
        glm::vec3 position = glm::vec3(0.0f, 0.0f, 5.0f);
        glm::vec3 front = glm::vec3(0.0f, 0.0f, -1.0f);
        glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f);
        float yaw = -90.0f;
        float pitch = 0.0f;

        Camera(glm::vec3 pos = glm::vec3(0.0f, 0.0f, 5.0f),
               glm::vec3 frontVec = glm::vec3(0.0f, 0.0f, -1.0f),
               glm::vec3 upVec = glm::vec3(0.0f, 1.0f, 0.0f),
               float y = -90.0f, float p = 0.0f)
            : position(pos), front(glm::normalize(frontVec)), up(glm::normalize(upVec)), yaw(y), pitch(p) {}

        void updateFront() {
            front = glm::normalize(glm::vec3(
                cos(glm::radians(yaw)) * cos(glm::radians(pitch)),
                sin(glm::radians(pitch)),
                sin(glm::radians(yaw)) * cos(glm::radians(pitch))
            ));
        }

        glm::mat4 getViewMatrix() const {
            return glm::lookAt(position, position + front, up);
        }

        void handleMovement(GLFWwindow* window, float deltaTime, bool& mouseLook) {
            float speed = 6.0f * deltaTime;

            // Toggle mouse look once per spacebar press instead of once per frame.
            static bool spaceWasDown = false;
            const bool spaceIsDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
            if (spaceIsDown && !spaceWasDown) {
                mouseLook = !mouseLook;
                glfwSetInputMode(window, GLFW_CURSOR,
                    mouseLook ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
            }
            spaceWasDown = spaceIsDown;

            static bool firstMouse = true;
            static double lastX = 0.0;
            static double lastY = 0.0;
            if (mouseLook) {
                double x, y;
                glfwGetCursorPos(window, &x, &y);
                if (firstMouse) {
                    lastX = x;
                    lastY = y;
                    firstMouse = false;
                }

                const float xOffset = static_cast<float>(x - lastX) * mouseSensitivity;
                const float yOffset = static_cast<float>(lastY - y) * mouseSensitivity;
                lastX = x;
                lastY = y;

                yaw += xOffset;
                pitch = glm::clamp(pitch + yOffset, -89.0f, 89.0f);
                updateFront();
            } else {
                // Reset cursor history so re-enabling look does not jump.
                firstMouse = true;
            }

            const glm::vec3 right = glm::normalize(glm::cross(front, up));
            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) position += speed * front;
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) position -= speed * front;
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) position -= speed * right;
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) position += speed * right;
            if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) speed = 12.0f * deltaTime;
        }
};

class Sphere {
    public:
        glm::vec3 position;
        float radius;

        Sphere(glm::vec3 pos = glm::vec3(0.0f), float r = 1.0f)
            : position(pos), radius(r) {}

        static bool initializeSharedMesh(int sectors = 32, int stacks = 16) {
            if (sharedVAO != 0) return true;
            if (sectors < 3 || stacks < 2) return false;

            std::vector<float> vertices;
            std::vector<unsigned int> indices;
            constexpr float pi = 3.14159265358979323846f;
            for (int i = 0; i <= stacks; ++i) {
                const float phi = pi * static_cast<float>(i) / stacks;
                for (int j = 0; j <= sectors; ++j) {
                    const float theta = 2.0f * pi * static_cast<float>(j) / sectors;
                    vertices.push_back(std::sin(phi) * std::cos(theta));
                    vertices.push_back(std::cos(phi));
                    vertices.push_back(std::sin(phi) * std::sin(theta));
                }
            }

            for (int i = 0; i < stacks; ++i) {
                for (int j = 0; j < sectors; ++j) {
                    const unsigned int first = i * (sectors + 1) + j;
                    const unsigned int second = first + sectors + 1;
                    indices.insert(indices.end(), {
                        first, second, first + 1,
                        second, second + 1, first + 1
                    });
                }
            }

            glGenVertexArrays(1, &sharedVAO);
            glGenBuffers(1, &sharedVBO);
            glGenBuffers(1, &sharedEBO);

            glBindVertexArray(sharedVAO);
            glBindBuffer(GL_ARRAY_BUFFER, sharedVBO);
            glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sharedEBO);
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), nullptr);
            glBindVertexArray(0);

            sharedIndexCount = static_cast<GLsizei>(indices.size());
            return true;
        }

        static void destroySharedMesh() {
            if (sharedEBO != 0) glDeleteBuffers(1, &sharedEBO);
            if (sharedVBO != 0) glDeleteBuffers(1, &sharedVBO);
            if (sharedVAO != 0) glDeleteVertexArrays(1, &sharedVAO);
            sharedEBO = sharedVBO = sharedVAO = 0;
            sharedIndexCount = 0;
        }

        glm::mat4 getModelMatrix() const {
            return glm::scale(glm::translate(glm::mat4(1.0f), position), glm::vec3(radius));
        }

        void draw() const {
            if (sharedVAO == 0 || radius <= 0.0f) return;
            glBindVertexArray(sharedVAO);
            glDrawElements(GL_TRIANGLES, sharedIndexCount, GL_UNSIGNED_INT, nullptr);
        }
        
        glm::vec3 getPosition() const { return position; }
        float getRadius() const { return radius; }

    private:
        inline static GLuint sharedVAO = 0;
        inline static GLuint sharedVBO = 0;
        inline static GLuint sharedEBO = 0;
        inline static GLsizei sharedIndexCount = 0;
};


class Receiver : public Sphere {
    public:
        float sensitivity;

        Receiver(glm::vec3 pos = glm::vec3(0.0f), float sens = 1.0f)
            : Sphere(pos, 0.5f), sensitivity(sens) {}
};

class Drone : public Sphere {
    public:
        Drone(glm::vec3 pos = glm::vec3(0.0f), float r = 1.0f)
            : Sphere(pos, r) {}
};

class Goal : public Sphere {
    public:
        Goal(glm::vec3 pos = glm::vec3(0.0f), float r = 0.5f)
            : Sphere(pos, r) {}
};


class Grid {
    public:
        int size;
        std::vector<float> vertices;

        explicit Grid(int gridSize = 100) : size(gridSize) {
            buildVertices();
        }

        void buildVertices() {
            vertices.clear();
            if (size < 1) return;

            for (int i = -size; i <= size; ++i) {
                const float p = static_cast<float>(i);
                // Lines parallel to the x and z axes.
                vertices.insert(vertices.end(), {
                    -static_cast<float>(size), 0.0f, p,
                     static_cast<float>(size), 0.0f, p,
                    p, 0.0f, -static_cast<float>(size),
                    p, 0.0f,  static_cast<float>(size)
                });
            }

            // Keep the original vertical axis line.
            vertices.insert(vertices.end(), {
                0.0f, -static_cast<float>(size), 0.0f,
                0.0f,  static_cast<float>(size), 0.0f
            });
        }
};


void framebuffer_size_callback(GLFWwindow* window, int width, int height){
    glViewport(0, 0, width, height);
    g_width = width;
    g_height = height;
}


static unsigned int CreateProgram(const std::string& vertexShaderPath, const std::string& fragmentShaderPath) {
    std::ifstream vertexFile(vertexShaderPath);
    std::ifstream fragmentFile(fragmentShaderPath);

    if (!vertexFile.is_open() || !fragmentFile.is_open()) {
        std::cerr << "Failed to open shader files\n";
        return 0;
    }

    std::string vertex;
    std::string line;
    while (std::getline(vertexFile, line)) {
        vertex += line + '\n';
    }

    std::string fragment;
    while (std::getline(fragmentFile, line)) {
        fragment += line + '\n';
    }

    const char* vertSource = vertex.c_str();
    const char* fragSource = fragment.c_str();

    unsigned int vertShader = glCreateShader(GL_VERTEX_SHADER);
    unsigned int fragShader = glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(vertShader, 1, &vertSource, NULL);
    glShaderSource(fragShader, 1, &fragSource, NULL);
    glCompileShader(vertShader);
    glCompileShader(fragShader);

    int success;
    char infoLog[512];

    glGetShaderiv(vertShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertShader, 512, NULL, infoLog);
        std::cerr << "Vertex shader compilation failed\n" << infoLog << std::endl;
    }
    glGetShaderiv(fragShader, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragShader, 512, NULL, infoLog);
        std::cerr << "Fragment shader compilation failed\n" << infoLog << std::endl;
    }

    unsigned int program = glCreateProgram();
    glAttachShader(program, vertShader);
    glAttachShader(program, fragShader);

    glLinkProgram(program);
    glValidateProgram(program);

    glDeleteShader(vertShader);
    glDeleteShader(fragShader);

    return program;
}

int main() {

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(WIDTH, HEIGHT, "Title", NULL, NULL);
    if(window == NULL) {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
        std::cout << "Failed to initialise GLAD" << std::endl;
        return -1;
    }
    glViewport(0, 0, WIDTH, HEIGHT);
    
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!Sphere::initializeSharedMesh()) {
        std::cerr << "Failed to initialize sphere mesh\n";
        glfwTerminate();
        return -1;
    }
    Drone drone(glm::vec3(0.0f, 10.0f, 0.0f));

    // Grid

    Grid grid(100);

    unsigned int grid_VBO, grid_VAO;
    glGenBuffers(1, &grid_VBO);
    glGenVertexArrays(1, &grid_VAO);
    glBindVertexArray(grid_VAO);

    glBindBuffer(GL_ARRAY_BUFFER, grid_VBO);
    glBufferData(GL_ARRAY_BUFFER, grid.vertices.size() * sizeof(float), grid.vertices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), 0);

    glBindVertexArray(0);

    unsigned int program = CreateProgram("vtxShader.glsl", "fragShader.glsl");

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glEnable(GL_DEPTH_TEST);
    
    glClearDepth(1.0);

    Camera camera(glm::vec3(0.0f, 10.0f, 10.0f), glm::vec3(0.0f, -1.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0f), -90.0f, -30.0f);
    glm::mat4 view = camera.getViewMatrix();

    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),
        (float) g_width / (float) g_height,
        0.1f,
        100.0f
    );

    const glm::mat4 grid_model = glm::mat4(1.0f);

    int model_loc = glGetUniformLocation(program, "u_Model");
    int view_loc = glGetUniformLocation(program, "u_View");
    int proj_loc = glGetUniformLocation(program, "u_Proj");

    float lastFrame = 0.0f;

    int colourLoc = glGetUniformLocation(program, "u_Colour");
    int lightingLoc = glGetUniformLocation(program, "u_UseLighting");

    Receiver receiver(glm::vec3(0.0f, 0.0f, 0.0f), 0.5f);
    float droneY = drone.position.y;


    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");
    ImGui::StyleColorsDark();


    while(!glfwWindowShouldClose(window))
    {

        float now = (float) glfwGetTime();
        dt = now - lastFrame;
        lastFrame = now;
        camera.handleMovement(window, dt, mouseLook);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ImGui::Begin("Drone Panel Control");
        ImGui::SliderFloat("Drone Y", &droneY, 0.0f, 100.0f, "%.1f");
        drone.position = glm::vec3(0.0f, droneY, 0.0f);
        ImGui::End();

        ImGui::Begin("Receiver Control Panel");
        ImGui::Text("Receiver position: (0, 0, 0)");
        ImGui::Text("Sound pressure received: %.1f dB", 77.8f -  20*log10(droneY/5));
        ImGui::End();

        view = camera.getViewMatrix();
        
        glClearColor(0.85, 0.85, 0.85, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(program);
        glUniformMatrix4fv(view_loc, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(proj_loc, 1, GL_FALSE, glm::value_ptr(projection));

        glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(grid_model));
        glUniform3f(colourLoc, 0.25, 0.25, 0.25);
        glUniform1i(lightingLoc, GL_FALSE);
        glBindVertexArray(grid_VAO);
        glDrawArrays(GL_LINES, 0, static_cast<GLsizei>(grid.vertices.size() / 3));

        glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(drone.getModelMatrix()));
        glUniform3f(colourLoc, 0.1, 0.1, 0.9);
        glUniform1i(lightingLoc, GL_TRUE);
        drone.draw();

        glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(receiver.getModelMatrix()));
        glUniform3f(colourLoc, 0.1, 0.8, 0.2);
        receiver.draw();

        /*
        glUniformMatrix4fv(model_loc, 1, GL_FALSE, glm::value_ptr(sphere2.getModelMatrix()));
        glUniform3f(colourLoc, 0.9, 0.2, 0.2);
        sphere2.draw();*/

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    Sphere::destroySharedMesh();
    glfwTerminate();
    return 0;
}
