#ifndef CAMERA_H
#define CAMERA_H
// Header
// Other includes
#include "Common/Types.h"

struct CameraInput {
    bool forward = false;
    bool back = false;
    bool left = false;
    bool right = false;
    bool up = false;
    bool down = false;
    bool mouseActive = false; // Mouse is captured and usable
    float mouseDX = 0.f;      // Delta, in pixels, since last frame
    float mouseDY = 0.f;
};

class Camera {
  public:
    glm::vec3 velocity{0.f};
    glm::vec3 position{0.f, 0.f, 5.f};
    // vertical rotation
    float pitch{0.f};
    // horizontal rotation
    float yaw{0.f};

    float moveSpeed{5.f}; // In units/sec
    float mouseSensitivity{1.f / 200.f};

    glm::mat4 getViewMatrix();
    glm::mat4 getRotationMatrix();

    void processInput(const CameraInput& in);

    void update(float dt);
};

#endif

#ifdef CAMERA_IMPL
#ifndef CAMERA_IMPL_H
  #define CAMERA_IMPL_H

  #include <glm/gtx/quaternion.hpp>
  #include <glm/gtx/transform.hpp>

void Camera::processInput(
  const CameraInput& in
) {
  velocity = glm::vec3{0.f};

  if (in.forward)
    velocity.z -= 1.f;
  if (in.back)
    velocity.z += 1.f;
  if (in.left)
    velocity.x -= 1.f;
  if (in.right)
    velocity.x += 1.f;
  if (in.up)
    velocity.y += 1.f;
  if (in.down)
    velocity.y -= 1.f;

  // Normalise to stop being faster in a diagonal
  // if (glm::length(velocity) > 0.f) {
  //  velocity = glm::normalize(velocity);
  //}
  // Except it's funnier this way

  if (in.mouseActive) {
    yaw += in.mouseDX * mouseSensitivity;
    pitch -= in.mouseDY * mouseSensitivity;
    pitch = glm::clamp(
      pitch, -glm::half_pi<float>() + 0.01f, glm::half_pi<float>() - 0.01f
    );
  }
}

void Camera::update(
  float dt
) {
  glm::mat4 cameraRotation = getRotationMatrix();
  position +=
    glm::vec3(cameraRotation * glm::vec4(velocity * moveSpeed * dt, 0.f));
}

glm::mat4 Camera::getViewMatrix() {
  glm::mat4 cameraTranslation = glm::translate(glm::mat4(1.f), position);
  glm::mat4 cameraRotation = getRotationMatrix();
  return glm::inverse(cameraTranslation * cameraRotation);
}

glm::mat4 Camera::getRotationMatrix() {
  glm::quat pitchRotation = glm::angleAxis(pitch, glm::vec3{1.f, 0.f, 0.f});
  glm::quat yawRotation = glm::angleAxis(yaw, glm::vec3{0.f, -1.f, 0.f});
  return glm::toMat4(yawRotation) * glm::toMat4(pitchRotation);
}

#endif
#endif
