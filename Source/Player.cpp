#include "../Header/Player.h"
#include "../Header/Consts.h"
#include <iostream>
#include <glm/ext/matrix_transform.hpp>

Player::Player(glm::vec3 startPos)
    : pos(startPos),
    yaw(-90.0f),
    pitch(0.0f),
    isInsideElevator(false),
    thirdPersonMode(true),
    cameraDistance(Consts::CAMERA_DISTANCE),
    cameraHeight(Consts::CAMERA_HEIGHT) {
    front = glm::vec3(0.0f, 0.0f, -1.0f);
    up = glm::vec3(0.0f, 1.0f, 0.0f);
}

void Player::update(GLFWwindow* window, float deltaTime) {
    float speed = Consts::PLAYER_SPEED * deltaTime;
    glm::vec3 walkFront = glm::normalize(glm::vec3(front.x, 0.0f, front.z));
    glm::vec3 walkRight = glm::normalize(glm::cross(walkFront, up));

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        pos += speed * walkFront;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        pos -= speed * walkFront;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        pos -= walkRight * speed;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        pos += walkRight * speed;
}

glm::mat4 Player::getViewMatrix() {
    if (thirdPersonMode) {
        glm::vec3 cameraPos = getCameraPosition();
        glm::vec3 lookAtTarget = pos + glm::vec3(0.0f, 0.5f, 0.0f);
        return glm::lookAt(cameraPos, lookAtTarget, up);
    } else {
        return glm::lookAt(pos, pos + front, up);
    }
}

glm::vec3 Player::getPlayerModelPosition() const {
    return pos - glm::vec3(0.0f, Consts::CAMERA_HEIGHT, 0.0f);
}

glm::vec3 Player::getCameraPosition() const {
    if (thirdPersonMode) {
		// Start with the ideal camera position
        float currentDistance = cameraDistance;
        glm::vec3 finalCameraPos{};

		// Boundaries for camera Y position based on current floor
        int currentFloor = (int)(pos.y / Consts::FLOOR_HEIGHT);
        float floorY = currentFloor * Consts::FLOOR_HEIGHT;
        float ceilingY = (currentFloor + 1) * Consts::FLOOR_HEIGHT;
        float minCameraY = floorY + 0.3f;
        float maxCameraY = ceilingY - 0.3f;

		// Find a valid camera position by checking for collisions and adjusting distance if necessary
        for (int attempt = 0; attempt < 10; attempt++) {
            glm::vec3 cameraOffset = -front * currentDistance;
            glm::vec3 testPos = pos + cameraOffset + glm::vec3(0.0f, cameraHeight, 0.0f);

            testPos.y = glm::clamp(testPos.y, minCameraY, maxCameraY);

            if (isInsideElevator) {
                float elevatorLeft = -0.95f;
                float elevatorRight = 0.95f;
                float elevatorBack = Consts::ELEVATOR_Z - 1.0f;
                float elevatorFront = Consts::Z_WALL_POS;

                testPos.x = glm::clamp(testPos.x, elevatorLeft + 0.1f, elevatorRight - 0.1f);
                testPos.z = glm::clamp(testPos.z, elevatorBack + 0.1f, elevatorFront - 0.1f);
            } else {
                float hallwayLeft = -(Consts::HALLWAY_WIDTH / 2.0f) + 0.2f;
                float hallwayRight = (Consts::HALLWAY_WIDTH / 2.0f) - 0.2f;
                float hallwayFront = (Consts::HALLWAY_LENGTH / 2.0f) - 0.2f;
                float hallwayBack = Consts::Z_WALL_POS + 0.2f;

                testPos.x = glm::clamp(testPos.x, hallwayLeft, hallwayRight);
                testPos.z = glm::clamp(testPos.z, hallwayBack, hallwayFront);
            }

			// Check if the test position is valid (not colliding with walls or elevator boundaries)
            glm::vec3 cameraOffsetActual = -front * currentDistance;
            glm::vec3 idealPos = pos + cameraOffsetActual + glm::vec3(0.0f, cameraHeight, 0.0f);

            float tolerance = 0.2f;
            if (glm::distance(testPos, idealPos) < tolerance) {
                finalCameraPos = testPos;
                break;
            }

			// Correct the camera position
            currentDistance *= 0.8f;
            if (currentDistance < 0.5f) {
                currentDistance = 0.5f;
                finalCameraPos = testPos;
                break;
            }
        }

        return finalCameraPos;
    } else {
        return pos;
    }
}

void Player::setViewMode(bool thirdPerson) {
	thirdPersonMode = thirdPerson;
}

void Player::handleMouse(double xpos, double ypos) {
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    const float MAX_LOOK_UP = 60.0f;
    const float MAX_LOOK_DOWN = -60.0f;

    pitch = glm::clamp(pitch, MAX_LOOK_DOWN, MAX_LOOK_UP);


    glm::vec3 direction;
    direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    direction.y = sin(glm::radians(pitch));
    direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    front = glm::normalize(direction);
}