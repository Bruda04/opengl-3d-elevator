#include "../Header/Elevator.h"
#include "../Header/shader.hpp"
#include "../Header/Consts.h"
#include "../Header/mesh.hpp"
#include <glm/gtc/type_ptr.hpp>
#include <iostream>

Elevator::Elevator(int startFloor)
    : currentFloor(startFloor), state(IDLE), doorOpenAmount(0.0f), doorTimer(0.0f) {
    yPosition = (float)startFloor * Consts::FLOOR_HEIGHT;
}

void Elevator::update(float deltaTime) {
    switch (state) {
    case MOVING_UP:
    case MOVING_DOWN:
    {
        if (floorQueue.empty()) {
            state = IDLE;
            break;
        }

        float targetY = (float)floorQueue.front() * Consts::FLOOR_HEIGHT;
        float dir = (targetY > yPosition) ? 1.0f : -1.0f;
        yPosition += dir * Consts::ELEVATOR_MOVE_SPEED * deltaTime;

        if (glm::abs(yPosition - targetY) < 0.05f) {
            yPosition = targetY;
            currentFloor = floorQueue.front();
            floorQueue.pop();
            state = DOOR_OPENING;
			doorExtended = false;
            fanOn = false;
        }
        break;
    }

    case DOOR_OPENING:
        doorOpenAmount += Consts::ELEVATOR_DOOR_SPEED * deltaTime;
        if (doorOpenAmount >= 1.0f) {
            doorOpenAmount = 1.0f;
            state = DOOR_OPEN;
            doorTimer = 0.0f;
        }
        break;

    case DOOR_OPEN:
        doorTimer += deltaTime;
        if (doorTimer >= Consts::ELEVATOR_DOOR_OPEN_TIME && !doorBlocked) {
            state = DOOR_CLOSING;
        }
        break;

    case DOOR_CLOSING:
        if (doorBlocked) {
            doorTimer = 0.0f;
            state = DOOR_OPENING;
            break;
		}

        doorOpenAmount -= Consts::ELEVATOR_DOOR_SPEED * deltaTime;
        if (doorOpenAmount <= 0.0f) {
            doorOpenAmount = 0.0f;
            state = IDLE;
        }
        break;

    case IDLE:
        if (!floorQueue.empty()) {
            float targetY = (float)floorQueue.front() * Consts::FLOOR_HEIGHT;
            state = (targetY > yPosition) ? MOVING_UP : MOVING_DOWN;
        }
        break;
    }
}

void Elevator::render(Shader& shader, Mesh& cubeMesh, unsigned int metalTex, unsigned int doorTex) {
    float EZ = Consts::ELEVATOR_Z;

    shader.use();
    shader.setBool("uUseLighting", false);

	shader.setTexture("uTexture", metalTex, 0);

    glm::mat4 backWall = glm::mat4(1.0f);
    backWall = glm::translate(backWall, glm::vec3(0.0f, yPosition + 1.5f, EZ - 1.0f));
    backWall = glm::scale(backWall, glm::vec3(2.1f, 3.0f, 0.1f));
    shader.setMat4("uM", backWall);
    cubeMesh.Draw(shader);

    glm::mat4 leftWall = glm::mat4(1.0f);
    leftWall = glm::translate(leftWall, glm::vec3(-1.0f, yPosition + 1.5f, Consts::Z_WALL_POS - 0.525f));
    leftWall = glm::scale(leftWall, glm::vec3(0.1f, 3.0f, 1.1f));
    shader.setMat4("uM", leftWall);
    cubeMesh.Draw(shader);

    glm::mat4 rightWall = glm::mat4(1.0f);
    rightWall = glm::translate(rightWall, glm::vec3(1.0f, yPosition + 1.5f, Consts::Z_WALL_POS - 0.525f));
    rightWall = glm::rotate(rightWall, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    rightWall = glm::scale(rightWall, glm::vec3(0.1f, 3.0f, 1.1f));
    shader.setMat4("uM", rightWall);
    cubeMesh.Draw(shader);

    glm::mat4 ceiling = glm::mat4(1.0f);
    ceiling = glm::translate(ceiling, glm::vec3(0.0f, yPosition + 3.0f, Consts::Z_WALL_POS - 0.525f));
    ceiling = glm::scale(ceiling, glm::vec3(2.1f, 0.1f, 1.1f));
    shader.setMat4("uM", ceiling);
    cubeMesh.Draw(shader);

    glm::mat4 liftFloor = glm::mat4(1.0f);
    liftFloor = glm::translate(liftFloor, glm::vec3(0.0f, yPosition, Consts::Z_WALL_POS - 0.525f));
    liftFloor = glm::rotate(liftFloor, glm::radians(180.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    liftFloor = glm::scale(liftFloor, glm::vec3(2.1f, 0.05f, 1.1f));
    shader.setMat4("uM", liftFloor);
    cubeMesh.Draw(shader);

	shader.setTexture("uTexture", doorTex, 0);
    float doorOffset = doorOpenAmount * 0.9f;

    glm::mat4 leftDoor = glm::mat4(1.0f);
    leftDoor = glm::translate(leftDoor, glm::vec3(-0.5f - doorOffset, yPosition + 1.5f, Consts::Z_WALL_POS));
    leftDoor = glm::scale(leftDoor, glm::vec3(1.0f, 3.0f, 0.05f));
    shader.setMat4("uM", leftDoor);
    cubeMesh.Draw(shader);

    glm::mat4 leftDoorIn = glm::mat4(1.0f);
    leftDoorIn = glm::translate(leftDoorIn, glm::vec3(-0.5f - doorOffset, yPosition + 1.5f, Consts::Z_WALL_POS));
    leftDoorIn = glm::rotate(leftDoorIn, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    leftDoorIn = glm::scale(leftDoorIn, glm::vec3(1.0f, 3.0f, 0.05f));
    shader.setMat4("uM", leftDoorIn);
    cubeMesh.Draw(shader);

    glm::mat4 rightDoor = glm::mat4(1.0f);
    rightDoor = glm::translate(rightDoor, glm::vec3(0.5f + doorOffset, yPosition + 1.5f, Consts::Z_WALL_POS));
    rightDoor = glm::scale(rightDoor, glm::vec3(1.0f, 3.0f, 0.05f));
    shader.setMat4("uM", rightDoor);
    cubeMesh.Draw(shader);

    glm::mat4 rightDoorIn = glm::mat4(1.0f);
    rightDoorIn = glm::translate(rightDoorIn, glm::vec3(0.5f + doorOffset, yPosition + 1.5f, Consts::Z_WALL_POS));
    rightDoorIn = glm::rotate(rightDoorIn, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    rightDoorIn = glm::scale(rightDoorIn, glm::vec3(1.0f, 3.0f, 0.05f));
    shader.setMat4("uM", rightDoorIn);
    cubeMesh.Draw(shader);
}

void Elevator::addFloorRequest(int floor) {
    if (floor < 0 || floor > 8) {
        return;
    }

    std::queue<int> temp = floorQueue;
    bool alreadyQueued = false;

    while (!temp.empty()) {
        if (temp.front() == floor) {
            alreadyQueued = true;
            break;
        }
        temp.pop();
    }

    if (!alreadyQueued && floor != currentFloor) {
        floorQueue.push(floor);
    } else if (floor == currentFloor) {
        state = DOOR_OPENING;
    }
}

void Elevator::openDoors() {
    if (state == MOVING_UP || state == MOVING_DOWN)
        return;

    bool hasMoreFloors = !floorQueue.empty();

    if (state == DOOR_CLOSING) {
        if (hasMoreFloors) {
            if (!doorExtended) {
                doorExtended = true;
                doorTimer = 0.0f;
                state = DOOR_OPENING;
            }
        } else {
            doorTimer = 0.0f;
            state = DOOR_OPENING;
        }

        return;
    }

    if (state == DOOR_OPEN) {
        if (hasMoreFloors) {
            if (!doorExtended) {
                doorExtended = true;
                doorTimer = 0.0f;
            }
        } else {
            doorTimer = 0.0f;
        }

        return;
    }

    if (state == IDLE) {
        doorExtended = false;
        state = DOOR_OPENING;
    }
}


void Elevator::closeDoors() {
    if (state == DOOR_OPEN) {
        state = DOOR_CLOSING;
    }
}

void Elevator::emergencyStop() {
    if (state == MOVING_UP || state == MOVING_DOWN) {
        while (!floorQueue.empty()) floorQueue.pop();
        state = DOOR_OPENING;
    }
}
