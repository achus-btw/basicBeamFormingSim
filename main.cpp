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
  if (!glfwInit()) {
    std::cerr << "Failed to initialize GLFW\n";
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

  // Create some data
  const int n_points = 8;
  vec4 points[n_points * 2 + 1];
  float d = 0.02843;
  points[0] = {0.1, 0.5, 1, 0};
  float p;
  for (int i = 1; i < n_points + 1; i++) {
    p = d * 3.14157;
    points[2 * i] = {points[0].x, points[0].y + d * i, 1, p};
    points[2 * i + 1] = {points[0].x, points[0].y - d * i, 1, -p};
  }
  float n = (float)n_points;
  int n_loc = glGetUniformLocation(shaderProgram, "n");
  int points_loc = glGetUniformLocation(shaderProgram, "points");
  int zoom_loc = glGetUniformLocation(shaderProgram, "zoom");

  while (!glfwWindowShouldClose(window)) {
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glUseProgram(shaderProgram);
    glUniform1f(n_loc, n);
    glUniform1f(zoom_loc, 400);
    glUniform4fv(points_loc, n_points * 2 + 1, (const float *)points);

    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

    glfwSwapBuffers(window);
    glfwPollEvents();
  }

  glDeleteVertexArrays(1, &VAO);
  glDeleteBuffers(1, &VBO);
  glDeleteBuffers(1, &EBO);
  glDeleteProgram(shaderProgram);

  glfwTerminate();
  return 0;
}
