#ifndef PLAYER_H
#define PLAYER_H

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

class Player {
public:
    glm::vec3 pos;
    glm::vec3 front;
    glm::vec3 up;
    float yaw, pitch;
    bool isInsideElevator;
    bool thirdPersonMode;
    float cameraDistance;
    float cameraHeight;

    Player(glm::vec3 startPos);
    void update(GLFWwindow* window, float deltaTime);
    glm::mat4 getViewMatrix();
    void handleMouse(double xpos, double ypos);
    glm::vec3 getPlayerModelPosition() const;
    glm::vec3 getCameraPosition() const;
    void setViewMode(bool thirdPerson);
	bool isThirdPersonMode() const { return thirdPersonMode; }

private:
    float lastX = 400, lastY = 300;
    bool firstMouse = true;
};

#endif  