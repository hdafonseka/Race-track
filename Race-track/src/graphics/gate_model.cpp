#include "gate_model.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

GateModel::GateModel()
    : vao_(0), vbo_(0), ebo_(0), textureID_(0), initialized_(false)
    , modelMatrix_(1.0f)
{
}

GateModel::~GateModel() {
    cleanup();
}

void GateModel::initialize(const glm::vec3& position, const glm::vec2& direction) {
    vertices_.clear();
    indices_.clear();

    // Gate dimensions (smaller and more proportional)
    float postWidth = 0.03f;
    float postHeight = 0.25f;
    float gateWidth = 0.2f;
    float topBarHeight = 0.03f;

    // Calculate rotation angle from direction (perpendicular to track)
    float angle = atan2(direction.y, direction.x);
    glm::vec3 forward(cos(angle), 0.0f, sin(angle));  // Track direction
    glm::vec3 right(sin(angle), 0.0f, -cos(angle));   // Perpendicular (right of track)
    glm::vec3 up(0.0f, 1.0f, 0.0f);

    // Left post vertices (8 vertices for a box)
    glm::vec3 leftBase = position - right * (gateWidth * 0.5f);
    float hw = postWidth * 0.5f;
    
    // Helper to add a box
    auto addBox = [&](const glm::vec3& center, const glm::vec3& size) {
        unsigned int baseIdx = static_cast<unsigned int>(vertices_.size());
        glm::vec3 hs = size * 0.5f; // half size

        // Define 8 corners of box
        glm::vec3 corners[8] = {
            center + glm::vec3(-hs.x, -hs.y, -hs.z),
            center + glm::vec3( hs.x, -hs.y, -hs.z),
            center + glm::vec3( hs.x,  hs.y, -hs.z),
            center + glm::vec3(-hs.x,  hs.y, -hs.z),
            center + glm::vec3(-hs.x, -hs.y,  hs.z),
            center + glm::vec3( hs.x, -hs.y,  hs.z),
            center + glm::vec3( hs.x,  hs.y,  hs.z),
            center + glm::vec3(-hs.x,  hs.y,  hs.z)
        };

        // Front face
        vertices_.push_back({corners[0], glm::vec3(0,0,-1), glm::vec2(0,0)});
        vertices_.push_back({corners[1], glm::vec3(0,0,-1), glm::vec2(1,0)});
        vertices_.push_back({corners[2], glm::vec3(0,0,-1), glm::vec2(1,1)});
        vertices_.push_back({corners[3], glm::vec3(0,0,-1), glm::vec2(0,1)});

        // Back face
        vertices_.push_back({corners[5], glm::vec3(0,0,1), glm::vec2(0,0)});
        vertices_.push_back({corners[4], glm::vec3(0,0,1), glm::vec2(1,0)});
        vertices_.push_back({corners[7], glm::vec3(0,0,1), glm::vec2(1,1)});
        vertices_.push_back({corners[6], glm::vec3(0,0,1), glm::vec2(0,1)});

        // Left face
        vertices_.push_back({corners[4], glm::vec3(-1,0,0), glm::vec2(0,0)});
        vertices_.push_back({corners[0], glm::vec3(-1,0,0), glm::vec2(1,0)});
        vertices_.push_back({corners[3], glm::vec3(-1,0,0), glm::vec2(1,1)});
        vertices_.push_back({corners[7], glm::vec3(-1,0,0), glm::vec2(0,1)});

        // Right face
        vertices_.push_back({corners[1], glm::vec3(1,0,0), glm::vec2(0,0)});
        vertices_.push_back({corners[5], glm::vec3(1,0,0), glm::vec2(1,0)});
        vertices_.push_back({corners[6], glm::vec3(1,0,0), glm::vec2(1,1)});
        vertices_.push_back({corners[2], glm::vec3(1,0,0), glm::vec2(0,1)});

        // Top face
        vertices_.push_back({corners[3], glm::vec3(0,1,0), glm::vec2(0,0)});
        vertices_.push_back({corners[2], glm::vec3(0,1,0), glm::vec2(1,0)});
        vertices_.push_back({corners[6], glm::vec3(0,1,0), glm::vec2(1,1)});
        vertices_.push_back({corners[7], glm::vec3(0,1,0), glm::vec2(0,1)});

        // Bottom face
        vertices_.push_back({corners[4], glm::vec3(0,-1,0), glm::vec2(0,0)});
        vertices_.push_back({corners[5], glm::vec3(0,-1,0), glm::vec2(1,0)});
        vertices_.push_back({corners[1], glm::vec3(0,-1,0), glm::vec2(1,1)});
        vertices_.push_back({corners[0], glm::vec3(0,-1,0), glm::vec2(0,1)});

        // Indices for 6 faces
        for (int face = 0; face < 6; ++face) {
            unsigned int faceBase = baseIdx + face * 4;
            indices_.push_back(faceBase + 0);
            indices_.push_back(faceBase + 1);
            indices_.push_back(faceBase + 2);
            indices_.push_back(faceBase + 0);
            indices_.push_back(faceBase + 2);
            indices_.push_back(faceBase + 3);
        }
    };

    // Left post
    glm::vec3 leftPostCenter = leftBase + glm::vec3(0, postHeight * 0.5f, 0);
    addBox(leftPostCenter, glm::vec3(postWidth, postHeight, postWidth));

    // Right post
    glm::vec3 rightBase = position + right * (gateWidth * 0.5f);
    glm::vec3 rightPostCenter = rightBase + glm::vec3(0, postHeight * 0.5f, 0);
    addBox(rightPostCenter, glm::vec3(postWidth, postHeight, postWidth));

    // Top bar - sits exactly on top of the posts
    // Bottom of top bar = top of posts (at postHeight)
    // Center of top bar = postHeight + topBarHeight * 0.5f
    glm::vec3 topBarCenter = (leftBase + rightBase) * 0.5f + glm::vec3(0, postHeight + topBarHeight * 0.5f, 0);
    // Top bar spans across the gate opening (perpendicular to track direction)
    // Width = gateWidth (across), Height = topBarHeight (thin), Depth = postWidth (same as posts)
    glm::vec3 topBarSize = glm::vec3(gateWidth, topBarHeight, postWidth);
    
    // Orient the top bar properly using rotation
    // We need to rotate the box so it spans across the gate opening
    unsigned int topBarBaseIdx = static_cast<unsigned int>(vertices_.size());
    
    // Create top bar with proper orientation
    glm::vec3 hs = topBarSize * 0.5f;
    glm::vec3 topBarCorners[8];
    
    // Build corners along the gate span (using right vector)
    for (int i = 0; i < 8; i++) {
        float x = (i & 1) ? hs.x : -hs.x;  // gate width direction (right vector)
        float y = (i & 2) ? hs.y : -hs.y;  // height
        float z = (i & 4) ? hs.z : -hs.z;  // depth (forward vector)
        
        topBarCorners[i] = topBarCenter + right * x + up * y + forward * z;
    }
    
    // Add vertices for top bar with proper orientation
    // Front face (toward track direction)
    vertices_.push_back({topBarCorners[0], forward, glm::vec2(0,0)});
    vertices_.push_back({topBarCorners[1], forward, glm::vec2(1,0)});
    vertices_.push_back({topBarCorners[3], forward, glm::vec2(1,1)});
    vertices_.push_back({topBarCorners[2], forward, glm::vec2(0,1)});

    // Back face
    vertices_.push_back({topBarCorners[4], -forward, glm::vec2(0,0)});
    vertices_.push_back({topBarCorners[5], -forward, glm::vec2(1,0)});
    vertices_.push_back({topBarCorners[7], -forward, glm::vec2(1,1)});
    vertices_.push_back({topBarCorners[6], -forward, glm::vec2(0,1)});

    // Left face
    vertices_.push_back({topBarCorners[0], -right, glm::vec2(0,0)});
    vertices_.push_back({topBarCorners[2], -right, glm::vec2(1,0)});
    vertices_.push_back({topBarCorners[6], -right, glm::vec2(1,1)});
    vertices_.push_back({topBarCorners[4], -right, glm::vec2(0,1)});

    // Right face
    vertices_.push_back({topBarCorners[1], right, glm::vec2(0,0)});
    vertices_.push_back({topBarCorners[3], right, glm::vec2(1,0)});
    vertices_.push_back({topBarCorners[7], right, glm::vec2(1,1)});
    vertices_.push_back({topBarCorners[5], right, glm::vec2(0,1)});

    // Top face
    vertices_.push_back({topBarCorners[2], up, glm::vec2(0,0)});
    vertices_.push_back({topBarCorners[3], up, glm::vec2(1,0)});
    vertices_.push_back({topBarCorners[7], up, glm::vec2(1,1)});
    vertices_.push_back({topBarCorners[6], up, glm::vec2(0,1)});

    // Bottom face
    vertices_.push_back({topBarCorners[0], -up, glm::vec2(0,0)});
    vertices_.push_back({topBarCorners[1], -up, glm::vec2(1,0)});
    vertices_.push_back({topBarCorners[5], -up, glm::vec2(1,1)});
    vertices_.push_back({topBarCorners[4], -up, glm::vec2(0,1)});

    // Indices for top bar
    for (int face = 0; face < 6; ++face) {
        unsigned int faceBase = topBarBaseIdx + face * 4;
        indices_.push_back(faceBase + 0);
        indices_.push_back(faceBase + 1);
        indices_.push_back(faceBase + 2);
        indices_.push_back(faceBase + 0);
        indices_.push_back(faceBase + 2);
        indices_.push_back(faceBase + 3);
    }

    // Calculate model matrix
    modelMatrix_ = glm::mat4(1.0f);
    modelMatrix_ = glm::translate(modelMatrix_, glm::vec3(0.0f)); // Already positioned in world space

    createDefaultTexture();
    setupMesh();
}

void GateModel::setupMesh() {
    if (vertices_.empty()) return;

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, vertices_.size() * sizeof(Vertex), vertices_.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices_.size() * sizeof(unsigned int), indices_.data(), GL_STATIC_DRAW);

    // Position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);

    // Normal
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));

    // UV
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, uv));

    glBindVertexArray(0);
    initialized_ = true;
}

void GateModel::createDefaultTexture() {
    // Create a procedural checkerboard texture
    const int width = 256;
    const int height = 256;
    unsigned char data[width * height * 3];

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            int idx = (y * width + x) * 3;
            bool checker = ((x / 32) + (y / 32)) % 2 == 0;
            unsigned char color = checker ? 255 : 50;
            data[idx + 0] = color; // R
            data[idx + 1] = color; // G
            data[idx + 2] = color; // B
        }
    }

    glGenTextures(1, &textureID_);
    glBindTexture(GL_TEXTURE_2D, textureID_);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glBindTexture(GL_TEXTURE_2D, 0);
}

void GateModel::draw() const {
    if (!initialized_) return;

    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void GateModel::cleanup() {
    if (initialized_) {
        glDeleteVertexArrays(1, &vao_);
        glDeleteBuffers(1, &vbo_);
        glDeleteBuffers(1, &ebo_);
        if (textureID_) glDeleteTextures(1, &textureID_);
        vao_ = vbo_ = ebo_ = textureID_ = 0;
        initialized_ = false;
    }
}

void GateModel::loadTexture(const std::string& texturePath) {
    // Placeholder for external texture loading
    // Would use stb_image here if needed
    createDefaultTexture();
}
