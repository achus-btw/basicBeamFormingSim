#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <cmath>
#include <fstream>
#include <glad/glad.h>
#include <iostream>
#include <sstream>
#include <string>
float wrap_2pi(float x) {
  float two_pi = 2.0f * M_PI;
  float result = fmod(x, two_pi);
  // fmod can return negative values, so normalize to [-2π, 2π]
  if (result > two_pi)
    result -= two_pi;
  if (result < -two_pi)
    result += two_pi;
  return result;
}
// Function to read shader source code from a file
#include <GLFW/glfw3.h>
std::string readShaderSource(const std::string &filePath) {
  std::ifstream shaderFile(filePath);
  if (!shaderFile.is_open()) {
    std::cerr << "ERROR::SHADER::FILE_NOT_SUCCESFULLY_READ: " << filePath
              << std::endl;
  }
  std::stringstream shaderStream;
  shaderStream << shaderFile.rdbuf();
  shaderFile.close();
  return shaderStream.str();
}

// Function to compile a shader and check for errors
unsigned int compileShader(unsigned int type, const std::string &source) {
  unsigned int id = glCreateShader(type);
  const char *src = source.c_str();
  glShaderSource(id, 1, &src, nullptr);
  glCompileShader(id);

  int result;
  glGetShaderiv(id, GL_COMPILE_STATUS, &result);
  if (result == GL_FALSE) {
    int length;
    glGetShaderiv(id, GL_INFO_LOG_LENGTH, &length);
    char *message = (char *)alloca(length * sizeof(char));
    glGetShaderInfoLog(id, length, &length, message);
    std::cerr << "ERROR::SHADER::"
              << (type == GL_VERTEX_SHADER ? "VERTEX" : "FRAGMENT")
              << "::COMPILATION_FAILED\n"
              << message << std::endl;
    glDeleteShader(id);
    return 0;
  }

  return id;
}

// Function to create a shader program
unsigned int createShaderProgram(const std::string &vertexShader,
                                 const std::string &fragmentShader) {
  unsigned int program = glCreateProgram();
  unsigned int vs = compileShader(GL_VERTEX_SHADER, vertexShader);
  unsigned int fs = compileShader(GL_FRAGMENT_SHADER, fragmentShader);

  glAttachShader(program, vs);
  glAttachShader(program, fs);
  glLinkProgram(program);
  glValidateProgram(program);

  glDeleteShader(vs);
  glDeleteShader(fs);

  return program;
}

int main() {
  float my_color[4];
  bool my_tool_active;
  if (!glfwInit()) {
    std::cerr << "Failed to initialize GLFw\n";
    return -1;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow *window = glfwCreateWindow(800, 600, "OpenGL Window", NULL, NULL);
  if (!window) {
    std::cerr << "Failed to create window\n";
    glfwTerminate();
    return -1;
  }

  glfwMakeContextCurrent(window);

  if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
    std::cerr << "Failed to initialize GLAD\n";
    return -1;
  }

  glViewport(0, 0, 800, 600);

  // Quad vertices for a full-screen quad
  float vertices[] = {// positions         // texture coords
                      -1.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f, -1.0f,
                      0.0f,  1.0f,  0.0f, 1.0f, 1.0f, 0.0f, 1.0f,
                      1.0f,  -1.0f, 1.0f, 0.0f, 0.0f, 1.0f};

  unsigned int indices[] = {0, 1, 2, 2, 3, 0};

  unsigned int VAO, VBO, EBO;
  glGenVertexArrays(1, &VAO);
  glGenBuffers(1, &VBO);
  glGenBuffers(1, &EBO);

  glBindVertexArray(VAO);

  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
  glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices,
               GL_STATIC_DRAW);

  // Position attribute
  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void *)0);
  glEnableVertexAttribArray(0);
  // Texture coord attribute
  glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float),
                        (void *)(3 * sizeof(float)));
  glEnableVertexAttribArray(1);

  std::string vertexShaderSource = readShaderSource("shader.vert");
  std::string fragmentShaderSource = readShaderSource("shader.frag");

  unsigned int shaderProgram =
      createShaderProgram(vertexShaderSource, fragmentShaderSource);

  // Define a simple vec2 struct
  struct vec4 {
    float x, y, amp, phase;
  };
  const float pi = 3.14157;
  const float zoom = 20;
  const int n_points = 200;
  vec4 points[n_points * 2 + 1];
  float frequency = 200;
  float lambda = 2 * pi / frequency;
  float d = lambda / 2;
  points[0] = {4.1, 4.1, 1, 0};
  float p;
  for (int i = 0; i < n_points * 2 + 1; i++) {
    p = d * (i + 1);
    points[i] = {points[0].x, points[0].y + d * i, 1, p};
  }
  float n = (float)n_points;
  int n_loc = glGetUniformLocation(shaderProgram, "n");
  int points_loc = glGetUniformLocation(shaderProgram, "points");
  int zoom_loc = glGetUniformLocation(shaderProgram, "zoom");
  int angle_loc = glGetUniformLocation(shaderProgram, "angle");
  int frequency_loc = glGetUniformLocation(shaderProgram, "frequency");

  // imgui setup
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  ImGui::StyleColorsDark();
  ImGui_ImplGlfw_InitForOpenGL(window, true);
  const char *glsl_version = "#version 130";
  ImGui_ImplOpenGL3_Init(glsl_version);

  float angle = 3.141;
  while (!glfwWindowShouldClose(window)) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    // Your ImGui code here
    ImGui::Begin("Hello, ImGui!");
    ImGui::Text("This is some text");
    if (ImGui::Button("Click me!"))
      printf("Button clicked!\n");
    ImGui::SliderFloat("angle", &angle, 0, 6.262);
    ImGui::End();

    // Rendering
    ImGui::Render();
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(shaderProgram);
    glUniform1f(n_loc, n);
    glUniform1f(angle_loc, angle);
    glUniform1f(zoom_loc, zoom);
    glUniform1f(frequency_loc, frequency);
    glUniform4fv(points_loc, n_points * 2 + 1, (const float *)points);

    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  glDeleteVertexArrays(1, &VAO);
  glDeleteBuffers(1, &VBO);
  glDeleteBuffers(1, &EBO);
  glDeleteProgram(shaderProgram);
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();
  glfwTerminate();
  return 0;
}
