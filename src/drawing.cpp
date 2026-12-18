#include "drawing.h"

#include <GL/glew.h>

#include "vec3f.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace {
constexpr float kPi = 3.14159265358979323846f;

struct Mat4 {
    std::array<float, 16> v{}; // Column-major, OpenGL convention.

    static Mat4 identity() {
        Mat4 m;
        m.v = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
        return m;
    }
    static Mat4 translation(const Vec3f& p) {
        Mat4 m = identity();
        m.v[12] = p.x; m.v[13] = p.y; m.v[14] = p.z;
        return m;
    }
    static Mat4 scale(const Vec3f& s) {
        Mat4 m{};
        m.v[0] = s.x; m.v[5] = s.y; m.v[10] = s.z; m.v[15] = 1.0f;
        return m;
    }
    static Mat4 rotationX(float angle) {
        Mat4 m = identity();
        const float c = std::cos(angle), s = std::sin(angle);
        m.v[5] = c;  m.v[6] = s;
        m.v[9] = -s; m.v[10] = c;
        return m;
    }
    static Mat4 perspective(float fovRadians, float aspect, float nearPlane, float farPlane) {
        Mat4 m{};
        const float f = 1.0f / std::tan(fovRadians * 0.5f);
        m.v[0] = f / aspect;
        m.v[5] = f;
        m.v[10] = (farPlane + nearPlane) / (nearPlane - farPlane);
        m.v[11] = -1.0f;
        m.v[14] = (2.0f * farPlane * nearPlane) / (nearPlane - farPlane);
        return m;
    }
    static Mat4 lookAt(const Vec3f& eye, const Vec3f& centre, const Vec3f& worldUp) {
        const Vec3f forward = (centre - eye).normalized();
        const Vec3f side = forward.cross(worldUp).normalized();
        const Vec3f up = side.cross(forward);
        Mat4 m = identity();
        m.v[0] = side.x;    m.v[1] = up.x;    m.v[2] = -forward.x;
        m.v[4] = side.y;    m.v[5] = up.y;    m.v[6] = -forward.y;
        m.v[8] = side.z;    m.v[9] = up.z;    m.v[10] = -forward.z;
        m.v[12] = -side.dot(eye);
        m.v[13] = -up.dot(eye);
        m.v[14] = forward.dot(eye);
        return m;
    }
};

Mat4 operator*(const Mat4& a, const Mat4& b) {
    Mat4 result{};
    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            float sum = 0.0f;
            for (int k = 0; k < 4; ++k) {
                sum += a.v[k * 4 + row] * b.v[column * 4 + k];
            }
            result.v[column * 4 + row] = sum;
        }
    }
    return result;
}

struct Vertex {
    float position[3];
    float normal[3];
};

struct Mesh {
    GLuint vao{0};
    GLuint vbo{0};
    GLuint ebo{0};
    GLsizei indexCount{0};

    void upload(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices) {
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ebo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                     vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)),
                     indices.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, position)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offsetof(Vertex, normal)));
        glBindVertexArray(0);
        indexCount = static_cast<GLsizei>(indices.size());
    }

    void draw() const {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, nullptr);
    }

    void destroy() {
        if (ebo) glDeleteBuffers(1, &ebo);
        if (vbo) glDeleteBuffers(1, &vbo);
        if (vao) glDeleteVertexArrays(1, &vao);
        vao = vbo = ebo = 0;
        indexCount = 0;
    }
};

std::vector<Vertex> makeCubeVertices(std::vector<unsigned int>& indices) {
    std::vector<Vertex> vertices;
    const auto face = [&vertices, &indices](Vec3f normal,
                                             Vec3f a, Vec3f b, Vec3f c, Vec3f d) {
        const unsigned int base = static_cast<unsigned int>(vertices.size());
        const Vec3f points[] = {a, b, c, d};
        for (const Vec3f& p : points) {
            vertices.push_back({{p.x, p.y, p.z}, {normal.x, normal.y, normal.z}});
        }
        const unsigned int local[] = {0, 1, 2, 0, 2, 3};
        for (unsigned int index : local) indices.push_back(base + index);
    };
    const float n = -0.5f, p = 0.5f;
    face({0,0,1},  {n,n,p}, {p,n,p}, {p,p,p}, {n,p,p});
    face({0,0,-1}, {p,n,n}, {n,n,n}, {n,p,n}, {p,p,n});
    face({1,0,0},  {p,n,p}, {p,n,n}, {p,p,n}, {p,p,p});
    face({-1,0,0}, {n,n,n}, {n,n,p}, {n,p,p}, {n,p,n});
    face({0,1,0},  {n,p,p}, {p,p,p}, {p,p,n}, {n,p,n});
    face({0,-1,0}, {n,n,n}, {p,n,n}, {p,n,p}, {n,n,p});
    return vertices;
}

void makeSphere(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices,
                int rings = 24, int sectors = 32) {
    for (int r = 0; r <= rings; ++r) {
        const float phi = kPi * static_cast<float>(r) / static_cast<float>(rings);
        for (int s = 0; s <= sectors; ++s) {
            const float theta = 2.0f * kPi * static_cast<float>(s) / static_cast<float>(sectors);
            const Vec3f normal{
                std::sin(phi) * std::cos(theta),
                std::cos(phi),
                std::sin(phi) * std::sin(theta)
            };
            vertices.push_back({{normal.x, normal.y, normal.z},
                                {normal.x, normal.y, normal.z}});
        }
    }
    for (int r = 0; r < rings; ++r) {
        for (int s = 0; s < sectors; ++s) {
            const unsigned int a = static_cast<unsigned int>(r * (sectors + 1) + s);
            const unsigned int b = a + static_cast<unsigned int>(sectors + 1);
            indices.insert(indices.end(), {a, b, a + 1, b, b + 1, a + 1});
        }
    }
}

GLuint compileShader(GLenum type, const char* source, std::string& error) {
    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (success == GL_FALSE) {
        GLint logLength = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength > 0 ? logLength : 1), '\0');
        glGetShaderInfoLog(shader, logLength, nullptr, log.data());
        error = "Shader compilation failed: " + log;
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

GLuint createProgram(std::string& error) {
    static const char* vertexSource = R"GLSL(
        #version 330 core
        layout(location = 0) in vec3 aPosition;
        layout(location = 1) in vec3 aNormal;
        uniform mat4 uModel;
        uniform mat4 uView;
        uniform mat4 uProjection;
        out vec3 vWorldPosition;
        out vec3 vNormal;
        void main() {
            vec4 world = uModel * vec4(aPosition, 1.0);
            vWorldPosition = world.xyz;
            vNormal = mat3(transpose(inverse(uModel))) * aNormal;
            gl_Position = uProjection * uView * world;
        }
    )GLSL";

    static const char* fragmentSource = R"GLSL(
        #version 330 core
        in vec3 vWorldPosition;
        in vec3 vNormal;
        uniform vec3 uColor;
        uniform vec3 uLightDirection;
        uniform vec3 uCameraPosition;
        out vec4 FragColor;
        void main() {
            vec3 normal = normalize(vNormal);
            float diffuse = max(dot(normal, normalize(-uLightDirection)), 0.0);
            float rim = pow(1.0 - max(dot(normal, normalize(uCameraPosition - vWorldPosition)), 0.0), 3.0);
            vec3 lit = uColor * (0.28 + 0.78 * diffuse) + uColor * rim * 0.12;
            float distanceToCamera = length(uCameraPosition - vWorldPosition);
            float fog = clamp((distanceToCamera - 38.0) / 600.0, 0.0, 0.86);
            vec3 fogColor = vec3(0.018, 0.025, 0.055);
            FragColor = vec4(mix(lit, fogColor, fog), 1.0);
        }
    )GLSL";

    const GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexSource, error);
    if (!vertex) return 0;
    const GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource, error);
    if (!fragment) {
        glDeleteShader(vertex);
        return 0;
    }

    const GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint success = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (success == GL_FALSE) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength > 0 ? logLength : 1), '\0');
        glGetProgramInfoLog(program, logLength, nullptr, log.data());
        error = "Shader program link failed: " + log;
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

struct HudVertex {
    float x, y;
    float r, g, b, a;
};

GLuint createHudProgram(std::string& error) {
    static const char* vertexSource = R"GLSL(
        #version 330 core
        layout(location = 0) in vec2 aPosition;
        layout(location = 1) in vec4 aColor;
        out vec4 vColor;
        void main() {
            gl_Position = vec4(aPosition, 0.0, 1.0);
            vColor = aColor;
        }
    )GLSL";
    static const char* fragmentSource = R"GLSL(
        #version 330 core
        in vec4 vColor;
        out vec4 FragColor;
        void main() { FragColor = vColor; }
    )GLSL";

    const GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexSource, error);
    if (!vertex) return 0;
    const GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource, error);
    if (!fragment) {
        glDeleteShader(vertex);
        return 0;
    }
    const GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint success = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (success == GL_FALSE) {
        GLint logLength = 0;
        glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
        std::string log(static_cast<std::size_t>(logLength > 0 ? logLength : 1), '\0');
        glGetProgramInfoLog(program, logLength, nullptr, log.data());
        error = "HUD shader program link failed: " + log;
        glDeleteProgram(program);
        return 0;
    }
    return program;
}

std::array<std::uint8_t, 7> glyphRows(char value) {
    switch (value) {
        case 'A': return {14,17,17,31,17,17,17};
        case 'B': return {30,17,17,30,17,17,30};
        case 'C': return {14,17,16,16,16,17,14};
        case 'D': return {30,17,17,17,17,17,30};
        case 'E': return {31,16,16,30,16,16,31};
        case 'F': return {31,16,16,30,16,16,16};
        case 'G': return {14,17,16,23,17,17,15};
        case 'H': return {17,17,17,31,17,17,17};
        case 'I': return {14,4,4,4,4,4,14};
        case 'J': return {7,2,2,2,18,18,12};
        case 'K': return {17,18,20,24,20,18,17};
        case 'L': return {16,16,16,16,16,16,31};
        case 'M': return {17,27,21,21,17,17,17};
        case 'N': return {17,25,21,19,17,17,17};
        case 'O': return {14,17,17,17,17,17,14};
        case 'P': return {30,17,17,30,16,16,16};
        case 'Q': return {14,17,17,17,21,18,13};
        case 'R': return {30,17,17,30,20,18,17};
        case 'S': return {15,16,16,14,1,1,30};
        case 'T': return {31,4,4,4,4,4,4};
        case 'U': return {17,17,17,17,17,17,14};
        case 'V': return {17,17,17,17,17,10,4};
        case 'W': return {17,17,17,21,21,21,10};
        case 'X': return {17,17,10,4,10,17,17};
        case 'Y': return {17,17,10,4,4,4,4};
        case 'Z': return {31,1,2,4,8,16,31};
        case '0': return {14,17,19,21,25,17,14};
        case '1': return {4,12,4,4,4,4,14};
        case '2': return {14,17,1,2,4,8,31};
        case '3': return {30,1,1,14,1,1,30};
        case '4': return {2,6,10,18,31,2,2};
        case '5': return {31,16,16,30,1,1,30};
        case '6': return {14,16,16,30,17,17,14};
        case '7': return {31,1,2,4,8,8,8};
        case '8': return {14,17,17,14,17,17,14};
        case '9': return {14,17,17,15,1,1,14};
        case ':': return {0,4,4,0,4,4,0};
        case '-': return {0,0,0,31,0,0,0};
        case '.': return {0,0,0,0,0,12,12};
        case '!': return {4,4,4,4,4,0,4};
        default:  return {0,0,0,0,0,0,0};
    }
}

void appendHudVertex(std::vector<HudVertex>& vertices, float x, float y,
                     const Vec3f& color, float alpha, int width, int height) {
    const float ndcX = 2.0f * x / static_cast<float>(width) - 1.0f;
    const float ndcY = 1.0f - 2.0f * y / static_cast<float>(height);
    vertices.push_back({ndcX, ndcY, color.x, color.y, color.z, alpha});
}

void addHudQuad(std::vector<HudVertex>& vertices, float x, float y, float w, float h,
                const Vec3f& color, float alpha, int width, int height) {
    appendHudVertex(vertices, x,     y,     color, alpha, width, height);
    appendHudVertex(vertices, x + w, y,     color, alpha, width, height);
    appendHudVertex(vertices, x + w, y + h, color, alpha, width, height);
    appendHudVertex(vertices, x,     y,     color, alpha, width, height);
    appendHudVertex(vertices, x + w, y + h, color, alpha, width, height);
    appendHudVertex(vertices, x,     y + h, color, alpha, width, height);
}

void addHudTriangle(std::vector<HudVertex>& vertices,
                    float x1, float y1, float x2, float y2, float x3, float y3,
                    const Vec3f& color, int width, int height) {
    appendHudVertex(vertices, x1, y1, color, 1.0f, width, height);
    appendHudVertex(vertices, x2, y2, color, 1.0f, width, height);
    appendHudVertex(vertices, x3, y3, color, 1.0f, width, height);
}

void addHudCircle(std::vector<HudVertex>& vertices, float cx, float cy, float radius,
                  const Vec3f& color, int width, int height) {
    constexpr int segments = 18;
    for (int i = 0; i < segments; ++i) {
        const float a0 = 2.0f * kPi * static_cast<float>(i) / segments;
        const float a1 = 2.0f * kPi * static_cast<float>(i + 1) / segments;
        addHudTriangle(vertices, cx, cy,
                       cx + std::cos(a0) * radius, cy + std::sin(a0) * radius,
                       cx + std::cos(a1) * radius, cy + std::sin(a1) * radius,
                       color, width, height);
    }
}

void addHudHeart(std::vector<HudVertex>& vertices, float x, float y, float size,
                 const Vec3f& color, int width, int height) {
    addHudTriangle(vertices,
                   x + size * 0.06f, y + size * 0.38f,
                   x + size * 0.94f, y + size * 0.38f,
                   x + size * 0.50f, y + size,
                   color, width, height);
    addHudCircle(vertices, x + size * 0.30f, y + size * 0.35f, size * 0.27f,
                 color, width, height);
    addHudCircle(vertices, x + size * 0.70f, y + size * 0.35f, size * 0.27f,
                 color, width, height);
}

void addHudText(std::vector<HudVertex>& vertices, const std::string& text,
                float x, float y, float scale, const Vec3f& color,
                int width, int height) {
    float cursor = x;
    for (char character : text) {
        const char c = (character >= 'a' && character <= 'z')
                           ? static_cast<char>(character - 'a' + 'A') : character;
        const auto rows = glyphRows(c);
        for (int row = 0; row < 7; ++row) {
            for (int column = 0; column < 5; ++column) {
                if ((rows[static_cast<std::size_t>(row)] & (1u << (4 - column))) != 0) {
                    addHudQuad(vertices, cursor + column * scale, y + row * scale,
                               scale * 0.84f, scale * 0.84f, color, 1.0f, width, height);
                }
            }
        }
        cursor += 6.0f * scale;
    }
}
} // namespace

struct drawing::Impl {
    GLuint program{0};
    GLuint hudProgram{0};
    GLuint hudVao{0};
    GLuint hudVbo{0};
    GLint modelLocation{-1};
    GLint viewLocation{-1};
    GLint projectionLocation{-1};
    GLint colorLocation{-1};
    GLint lightLocation{-1};
    GLint cameraLocation{-1};
    Mesh cube;
    Mesh sphere;
    bool ready{false};

    void renderMesh(const Mesh& mesh, const Mat4& model, const Vec3f& color) const {
        glUniformMatrix4fv(modelLocation, 1, GL_FALSE, model.v.data());
        glUniform3f(colorLocation, color.x, color.y, color.z);
        mesh.draw();
    }

    void cubeAt(const Vec3f& position, const Vec3f& size, const Vec3f& color) const {
        const Mat4 model = Mat4::translation(position) * Mat4::scale(size);
        renderMesh(cube, model, color);
    }

    void sphereAt(const Vec3f& position, float radius, const Vec3f& color,
                  float rollAngle = 0.0f) const {
        const Mat4 model = Mat4::translation(position) * Mat4::rotationX(rollAngle) *
                           Mat4::scale({radius, radius, radius});
        renderMesh(sphere, model, color);
    }

    void initializeHud() {
        static const float vertices[] = {0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f};
        glGenVertexArrays(1, &hudVao);
        glGenBuffers(1, &hudVbo);
        glBindVertexArray(hudVao);
        glBindBuffer(GL_ARRAY_BUFFER, hudVbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_DYNAMIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(HudVertex),
                              reinterpret_cast<void*>(offsetof(HudVertex, x)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(HudVertex),
                              reinterpret_cast<void*>(offsetof(HudVertex, r)));
        glBindVertexArray(0);
    }

    void drawHud(const Game& game, int width, int height) const {
        std::vector<HudVertex> vertices;
        vertices.reserve(12000);

        const Vec3f panel{0.015f, 0.035f, 0.075f};
        const Vec3f white{0.88f, 0.95f, 1.0f};
        const Vec3f muted{0.36f, 0.58f, 0.68f};
        const Vec3f cyan{0.20f, 0.90f, 1.0f};
        const Vec3f gold{1.0f, 0.78f, 0.22f};

        // Compact score panel.
        addHudQuad(vertices, 18.0f, 18.0f, 390.0f, 78.0f, panel, 0.86f, width, height);
        addHudText(vertices, "SCORE " + std::to_string(game.score()), 34.0f, 29.0f,
                   3.0f, white, width, height);
        addHudText(vertices, "BEST " + std::to_string(game.highScore()), 34.0f, 59.0f,
                   2.5f, gold, width, height);

        // Three hearts are always shown; lost lives become dim.
        const float livesPanelX = static_cast<float>(width) - 188.0f;
        addHudQuad(vertices, livesPanelX - 14.0f, 18.0f, 170.0f, 78.0f,
                   panel, 0.86f, width, height);
        addHudText(vertices, "LIVES", livesPanelX, 29.0f, 2.5f, white, width, height);
        for (int i = 0; i < 3; ++i) {
            const Vec3f heartColor = i < game.lives()
                ? Vec3f{1.0f, 0.16f, 0.28f} : Vec3f{0.22f, 0.27f, 0.34f};
            addHudHeart(vertices, livesPanelX + i * 42.0f, 56.0f, 28.0f,
                        heartColor, width, height);
        }

        // Course progress bar.
        const float barX = 24.0f;
        const float barY = static_cast<float>(height) - 26.0f;
        const float barWidth = static_cast<float>(width) - 48.0f;
        const float progress = std::clamp(game.distanceTravelled() / game.trackLength(), 0.0f, 1.0f);
        addHudQuad(vertices, barX, barY, barWidth, 8.0f, panel, 0.92f, width, height);
        if (progress > 0.0f) {
            addHudQuad(vertices, barX, barY, barWidth * progress, 8.0f,
                       cyan, 1.0f, width, height);
        }
        addHudText(vertices, "PROGRESS", 26.0f, barY - 22.0f, 1.7f, muted, width, height);

        if (game.state() != GameState::Running) {
            const float boxWidth = std::min(520.0f, static_cast<float>(width) - 36.0f);
            const float boxHeight = 174.0f;
            const float boxX = (static_cast<float>(width) - boxWidth) * 0.5f;
            const float boxY = (static_cast<float>(height) - boxHeight) * 0.5f;
            addHudQuad(vertices, boxX, boxY, boxWidth, boxHeight,
                       panel, 0.94f, width, height);

            if (game.state() == GameState::Ready) {
                addHudText(vertices, "NEON RUN", boxX + (boxWidth - 192.0f) * 0.5f,
                           boxY + 34.0f, 4.0f, cyan, width, height);
                addHudText(vertices, "PRESS ENTER TO START", boxX + 42.0f,
                           boxY + 103.0f, 2.5f, white, width, height);
            } else if (game.state() == GameState::Won) {
                const std::string title = "COURSE CLEARED";
                const float textWidth = static_cast<float>(title.size()) * 24.0f;
                addHudText(vertices, title, boxX + (boxWidth - textWidth) * 0.5f,
                           boxY + 34.0f, 4.0f, Vec3f{0.25f, 1.0f, 0.66f}, width, height);
                addHudText(vertices, "PRESS R TO RETRY", boxX + 78.0f,
                           boxY + 103.0f, 2.5f, white, width, height);
            } else {
                const std::string title = "GAME OVER";
                const float textWidth = static_cast<float>(title.size()) * 24.0f;
                addHudText(vertices, title, boxX + (boxWidth - textWidth) * 0.5f,
                           boxY + 34.0f, 4.0f, Vec3f{1.0f, 0.24f, 0.30f}, width, height);
                addHudText(vertices, "PRESS R TO RETRY", boxX + 78.0f,
                           boxY + 103.0f, 2.5f, white, width, height);
            }
        }

        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(hudProgram);
        glBindVertexArray(hudVao);
        glBindBuffer(GL_ARRAY_BUFFER, hudVbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(vertices.size() * sizeof(HudVertex)),
                     vertices.data(), GL_DYNAMIC_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));
        glBindVertexArray(0);
        glUseProgram(0);
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
    }
};

drawing::drawing() : impl_(std::make_unique<Impl>()) {}

drawing::~drawing() {
    shutdown();
}

bool drawing::initialize(std::string& error) {
    if (!impl_) impl_ = std::make_unique<Impl>();
    if (impl_->ready) return true;

    impl_->program = createProgram(error);
    if (!impl_->program) return false;
    impl_->hudProgram = createHudProgram(error);
    if (!impl_->hudProgram) {
        glDeleteProgram(impl_->program);
        impl_->program = 0;
        return false;
    }
    impl_->initializeHud();

    impl_->modelLocation = glGetUniformLocation(impl_->program, "uModel");
    impl_->viewLocation = glGetUniformLocation(impl_->program, "uView");
    impl_->projectionLocation = glGetUniformLocation(impl_->program, "uProjection");
    impl_->colorLocation = glGetUniformLocation(impl_->program, "uColor");
    impl_->lightLocation = glGetUniformLocation(impl_->program, "uLightDirection");
    impl_->cameraLocation = glGetUniformLocation(impl_->program, "uCameraPosition");

    std::vector<unsigned int> cubeIndices;
    const std::vector<Vertex> cubeVertices = makeCubeVertices(cubeIndices);
    impl_->cube.upload(cubeVertices, cubeIndices);

    std::vector<Vertex> sphereVertices;
    std::vector<unsigned int> sphereIndices;
    makeSphere(sphereVertices, sphereIndices);
    impl_->sphere.upload(sphereVertices, sphereIndices);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDisable(GL_CULL_FACE); // Keep generated meshes robust to winding differences.
    impl_->ready = true;
    return true;
}

void drawing::draw(const Game& game, int framebufferWidth, int framebufferHeight) {
    if (!impl_ || !impl_->ready) return;
    const int width = framebufferWidth > 0 ? framebufferWidth : 1;
    const int height = framebufferHeight > 0 ? framebufferHeight : 1;
    glViewport(0, 0, width, height);
    glClearColor(0.018f, 0.025f, 0.055f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    const Ball& ball = game.ball();
    const Vec3f cameraPosition{ball.position.x * 0.60f,
                               ball.position.y + 6.0f,
                               ball.position.z + 12.5f};
    const Vec3f cameraTarget{ball.position.x * 0.72f,
                             ball.position.y + 0.15f,
                             ball.position.z - 9.0f};
    const Mat4 view = Mat4::lookAt(cameraPosition, cameraTarget, {0.0f, 1.0f, 0.0f});
    const Mat4 projection = Mat4::perspective(62.0f * kPi / 180.0f,
                                               static_cast<float>(width) / static_cast<float>(height),
                                               0.1f, 820.0f);

    glUseProgram(impl_->program);
    glUniformMatrix4fv(impl_->viewLocation, 1, GL_FALSE, view.v.data());
    glUniformMatrix4fv(impl_->projectionLocation, 1, GL_FALSE, projection.v.data());
    glUniform3f(impl_->lightLocation, -0.45f, -1.0f, -0.35f);
    glUniform3f(impl_->cameraLocation, cameraPosition.x, cameraPosition.y, cameraPosition.z);

    // The track is sized from the same endpoint used by Game's win condition.
    constexpr float trackStartZ = 12.0f;
    const float trackEndZ = game.trackEndZ();
    const float trackLength = trackStartZ - trackEndZ;
    const float trackCentreZ = (trackStartZ + trackEndZ) * 0.5f;
    impl_->cubeAt({0.0f, -0.30f, trackCentreZ}, {14.0f, 0.60f, trackLength}, {0.075f, 0.105f, 0.17f});
    impl_->cubeAt({-7.15f, 0.48f, trackCentreZ}, {0.45f, 1.15f, trackLength}, {0.08f, 0.48f, 0.68f});
    impl_->cubeAt({ 7.15f, 0.48f, trackCentreZ}, {0.45f, 1.15f, trackLength}, {0.08f, 0.48f, 0.68f});

    // Three-lane guide lines and transverse markers span the full course.
    impl_->cubeAt({-2.0f, 0.012f, trackCentreZ}, {0.035f, 0.025f, trackLength - 5.0f}, {0.05f, 0.24f, 0.32f});
    impl_->cubeAt({ 2.0f, 0.012f, trackCentreZ}, {0.035f, 0.025f, trackLength - 5.0f}, {0.05f, 0.24f, 0.32f});
    const int markerCount = static_cast<int>(std::ceil(trackLength / 10.0f));
    for (int i = 0; i <= markerCount; ++i) {
        const float z = trackStartZ - static_cast<float>(i) * 10.0f;
        if (z < trackEndZ) break;
        if (z > ball.position.z + 18.0f || z < ball.position.z - 300.0f) continue;
        impl_->cubeAt({0.0f, 0.018f, z}, {13.8f, 0.025f, 0.075f}, {0.035f, 0.14f, 0.20f});
    }

    // Tall edge pylons repeat along the extended route.
    const int pylonCount = static_cast<int>(std::ceil(trackLength / 18.0f));
    for (int i = 0; i <= pylonCount; ++i) {
        const float z = trackStartZ - 8.0f - static_cast<float>(i) * 18.0f;
        if (z < trackEndZ - 4.0f) break;
        if (z > ball.position.z + 18.0f || z < ball.position.z - 300.0f) continue;
        impl_->cubeAt({-8.35f, 2.0f, z}, {0.28f, 4.0f, 0.28f}, {0.12f, 0.30f, 0.55f});
        impl_->cubeAt({ 8.35f, 2.0f, z}, {0.28f, 4.0f, 0.28f}, {0.12f, 0.30f, 0.55f});
    }

    // Hazards and collectibles are supplied by game logic, not created by the renderer.
    for (const Obstacle& obstacle : game.obstacles()) {
        if (obstacle.active && obstacle.position.z <= ball.position.z + 18.0f &&
            obstacle.position.z >= ball.position.z - 300.0f) {
            impl_->cubeAt(obstacle.position, obstacle.size, {0.90f, 0.19f, 0.12f});
            impl_->cubeAt({obstacle.position.x, obstacle.position.y + obstacle.size.y * 0.5f + 0.08f,
                           obstacle.position.z},
                          {obstacle.size.x * 0.72f, 0.10f, obstacle.size.z * 0.72f},
                          {1.0f, 0.47f, 0.12f});
        }
    }

    for (const Collectible& collectible : game.collectibles()) {
        if (!collectible.collected && collectible.position.z <= ball.position.z + 18.0f &&
            collectible.position.z >= ball.position.z - 300.0f) {
            impl_->sphereAt(collectible.position, 0.38f, {1.0f, 0.72f, 0.12f});
        }
    }

    // Finish arch is rendered when the player approaches it.
    if (trackEndZ <= ball.position.z + 18.0f && trackEndZ >= ball.position.z - 300.0f) {
        impl_->cubeAt({-6.3f, 2.2f, trackEndZ}, {0.45f, 4.4f, 0.55f}, {0.10f, 0.72f, 0.64f});
        impl_->cubeAt({ 6.3f, 2.2f, trackEndZ}, {0.45f, 4.4f, 0.55f}, {0.10f, 0.72f, 0.64f});
        impl_->cubeAt({0.0f, 4.25f, trackEndZ}, {13.0f, 0.45f, 0.55f}, {0.10f, 0.72f, 0.64f});
    }

    // The ball is a physics object rendered independently of the game update.
    impl_->sphereAt(ball.position, ball.radius, {0.10f, 0.82f, 0.96f}, ball.rollAngle);

    glBindVertexArray(0);
    glUseProgram(0);
    impl_->drawHud(game, width, height);
}

void drawing::shutdown() {
    if (!impl_) return;
    impl_->cube.destroy();
    impl_->sphere.destroy();
    if (impl_->hudVbo) glDeleteBuffers(1, &impl_->hudVbo);
    if (impl_->hudVao) glDeleteVertexArrays(1, &impl_->hudVao);
    impl_->hudVbo = 0;
    impl_->hudVao = 0;
    if (impl_->hudProgram) {
        glDeleteProgram(impl_->hudProgram);
        impl_->hudProgram = 0;
    }
    if (impl_->program) {
        glDeleteProgram(impl_->program);
        impl_->program = 0;
    }
    impl_->ready = false;
}
