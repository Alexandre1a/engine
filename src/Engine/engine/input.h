#ifndef INPUT_H
#define INPUT_H
#include "camera.h"
#include <GLFW/glfw3.h>

class InputHandler {
  public:
    // Capture de la souris tant que le clic droit est maintenu
    // (comme dans la plupart des éditeurs, et compatible avec ImGui)
    CameraInput poll(
      GLFWwindow* window,
      bool viewportHovered
    );
    bool isCaptured() const {
      return _captured;
    }

  private:
    bool _captured{false};
    bool _hasLastPos{false};
    bool _prevClick{false};
    bool _prevEsc{false};
    double _lastX{0.0};
    double _lastY{0.0};

    void setCapture(
      GLFWwindow* window,
      bool capture
    );
};

#endif

#ifdef INPUT_IMPL
#ifndef INPUT_IMPL_H
  #define INPUT_IMPL_H

void InputHandler::setCapture(
  GLFWwindow* window,
  bool capture
) {
  if (capture == _captured)
    return;
  _captured = capture;
  _hasLastPos = false; // évite un gros saut au premier delta

  glfwSetInputMode(
    window, GLFW_CURSOR, capture ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL
  );

  // Entrée brute (sans accélération souris) si supportée
  if (glfwRawMouseMotionSupported()) {
    glfwSetInputMode(
      window, GLFW_RAW_MOUSE_MOTION, capture ? GLFW_TRUE : GLFW_FALSE
    );
  }
}

CameraInput InputHandler::poll(
  GLFWwindow* window,
  bool viewportHovered
) {
  CameraInput in;

  bool click = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
  bool esc = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
  bool clickPressed = click && !_prevClick;
  bool escPressed = esc && !_prevEsc;
  _prevClick = click;
  _prevEsc = esc;

  // Pas de focus : on relâche tout et on renvoie un input vide
  if (!glfwGetWindowAttrib(window, GLFW_FOCUSED)) {
    setCapture(window, false);
    return in;
  }

  // Clavier : état réel, pas d'événements
  // On ne bouge que si la souris est capturée, pour ne pas
  // déplacer la caméra en tapant dans un champ ImGui
  if (_captured) {
    if (escPressed) {
      setCapture(window, false);
      return in;
    }
  } else if (clickPressed && viewportHovered) {
    setCapture(window, true);
    return in; // pas de delta sur cette frame
  }

  if (!_captured)
    return in;

  in.forward = glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS;
  in.back = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;
  in.left = glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS;
  in.right = glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS;
  in.up = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
  in.down = glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS;

  double x, y;
  glfwGetCursorPos(window, &x, &y);
  if (_hasLastPos) {
    in.mouseDX = (float)(x - _lastX);
    in.mouseDY = (float)(y - _lastY);
  }
  _lastX = x;
  _lastY = y;
  _hasLastPos = true;
  in.mouseActive = true;

  return in;
}

#endif
#endif
