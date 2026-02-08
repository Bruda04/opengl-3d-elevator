#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <map>
#include <set>
#include <iostream>
#include <vector>
#include <string>

#include "../Header/shader.hpp"
#include "../Header/model.hpp"
#include "../Header/FrameLimiter.h"
#include "../Header/mesh.hpp"
#include "../Header/CubeData.h"
#include "../Header/Elevator.h"
#include "../Header/Player.h"
#include "../Header/Util.h"
#include "../Header/Consts.h"

Player* player;
Elevator* elevator;
Mesh* cubeMesh;
Shader* shader;
Shader* uiShader;
Model* lampModel;
Model* plant1Model;
Model* plant2Model;
Model* plant3Model;
Model* playerModel;
float lastFrame = 0.0f;
float deltaTime = 0.0f;
unsigned int uiVAO = 0;
unsigned int uiVBO = 0;
unsigned int uiEBO = 0;

std::set<int> activeButtons;
bool stopButtonActive = false;
bool ventButtonActive = false;

bool depthTestEnabled = true;
bool cullFaceEnabled = true;

struct Button3D {
    glm::vec3 relativePos;
    float radius;
    unsigned int textureID;
    unsigned int textureActiveID;
    int floorNumber;
};
std::vector<Button3D> panelButtons;

void createPanelButtons(const std::vector<unsigned int>& texs, const std::vector<unsigned int>& texsActive,
    unsigned int openTex, unsigned int openTexActive,
    unsigned int closeTex, unsigned int closeTexActive,
    unsigned int stopTex, unsigned int stopTexActive,
    unsigned int ventTex, unsigned int ventTexActive,
    unsigned int subTex, unsigned int subTexActive) {

    panelButtons.clear();

    float controlY = 0.8f;
    float startZ = -0.7f;
    float spacingZ = 0.12f;

    panelButtons.push_back({ glm::vec3(0.95f, controlY, startZ), 0.05f, openTex, openTexActive, -1 });
    panelButtons.push_back({ glm::vec3(0.95f, controlY, startZ + spacingZ), 0.05f, closeTex, closeTexActive, -2 });
    panelButtons.push_back({ glm::vec3(0.95f, controlY, startZ + 2 * spacingZ), 0.05f, stopTex, stopTexActive, -3 });
    panelButtons.push_back({ glm::vec3(0.95f, controlY, startZ + 3 * spacingZ), 0.05f, ventTex, ventTexActive, -4 });

    float floorStartY = 1.0f;
    float floorRowSpacing = 0.18f;
    float floorColSpacing = 0.22f;
    float floorStartZ = -0.6f;

    panelButtons.push_back({ glm::vec3(0.95f, floorStartY, floorStartZ), 0.07f, subTex, subTexActive, 0 });

    panelButtons.push_back({ glm::vec3(0.95f, floorStartY, floorStartZ + floorColSpacing), 0.07f, texs[0], texsActive[0], 1 });

    for (int i = 2; i <= 7; i++) {
        int pairIdx = i - 2;
        int row = (pairIdx / 2) + 1;
        int col = pairIdx % 2;

        panelButtons.push_back({
            glm::vec3(0.95f, floorStartY + (row * floorRowSpacing), floorStartZ + (col * floorColSpacing)),
            0.07f,
            texs[i - 1],
            texsActive[i - 1],
            i 
            });
    }
}

void drawScene(const glm::mat4& view, const glm::mat4& projection, unsigned int floorTex, unsigned int wallTex, unsigned int metalTex, unsigned int doorTex, unsigned int ceilingTex, const std::vector<unsigned int>& floorButtonTexsActive, unsigned int basementButtonTexActive) {
    shader->use();
    shader->setMat4("uV", view);
    shader->setMat4("uP", projection);

    std::vector<glm::vec3> allLightPositions;
    std::vector<glm::vec3> allLightColors;

    glm::vec3 ePos = glm::vec3(0.0f, elevator->getY(), Consts::ELEVATOR_Z);

    for (int i = 0; i < panelButtons.size(); i++) {
        bool isActive = false;
        if (panelButtons[i].floorNumber == -1) {
            isActive = (activeButtons.find(-1) != activeButtons.end());
        } else if (panelButtons[i].floorNumber == -2) {
            isActive = (activeButtons.find(-2) != activeButtons.end());
        } else if (panelButtons[i].floorNumber == -3) {
            isActive = stopButtonActive;
        } else if (panelButtons[i].floorNumber == -4) {
            isActive = ventButtonActive;
        } else if (panelButtons[i].floorNumber >= 0) {
            isActive = (activeButtons.find(panelButtons[i].floorNumber) != activeButtons.end());
        }

        if (isActive) {
            glm::vec3 buttonWorldPos = ePos + panelButtons[i].relativePos;
            glm::vec3 buttonLightPos = buttonWorldPos + glm::vec3(-0.1f, 0.0f, 0.0f);

			glm::vec3 buttonLightColor = glm::vec3(1.0f, 1.0f, 1.0f);

            allLightPositions.push_back(buttonLightPos);
            allLightColors.push_back(buttonLightColor);
        }
    }

    glm::vec3 lampPosInElevator = ePos + glm::vec3(-0.9f, 2.2f, -0.5f);
    allLightPositions.push_back(lampPosInElevator + glm::vec3(0.3f, -0.2f, 0.0f));
    allLightColors.push_back(glm::vec3(1.0f, 1.0f, 1.0f));

    for (int i = 0; i < Consts::NUM_FLOORS; i++) {
        glm::vec3 lampPos = glm::vec3(-Consts::HALLWAY_WIDTH / 2.0f + 0.2f, i * Consts::FLOOR_HEIGHT + 2.2f, 0.0f);
        allLightPositions.push_back(lampPos + glm::vec3(0.4f, -0.2f, 0.0f));
        allLightColors.push_back(glm::vec3(1.0f, 1.0f, 1.0f));
    }

    shader->setInt("uNumLights", allLightPositions.size());
    if (!allLightPositions.empty()) {
        shader->setVec3Array("uLightPos", allLightPositions);
        shader->setVec3Array("uLightColor", allLightColors);
    }
    shader->setVec3("uViewPos", player->pos);


    shader->setBool("uUseLighting", false);

    for (int i = 0; i < Consts::NUM_FLOORS; i++) {
        shader->setTexture("uTexture", floorTex, 0);

        glm::mat4 modelFloor = glm::mat4(1.0f);
        modelFloor = glm::translate(modelFloor, glm::vec3(0.0f, i * Consts::FLOOR_HEIGHT, 0.0f));
		modelFloor = glm::rotate(modelFloor, glm::radians(180.0f), glm::vec3(1.0f, 0.0f, 0.0f));
        modelFloor = glm::scale(modelFloor, glm::vec3(Consts::HALLWAY_WIDTH, 0.1f, Consts::HALLWAY_LENGTH));
        shader->setMat4("uM", modelFloor);
        cubeMesh->Draw(*shader);

        shader->setTexture("uTexture", ceilingTex, 0);


        glm::mat4 modelCeiling = glm::mat4(1.0f);
        modelCeiling = glm::translate(modelCeiling, glm::vec3(0.0f, (i + 1) * Consts::FLOOR_HEIGHT - 0.1f, 0.0f));
        modelCeiling = glm::scale(modelCeiling, glm::vec3(Consts::HALLWAY_WIDTH, 0.1f, Consts::HALLWAY_LENGTH));
        shader->setMat4("uM", modelCeiling);
        cubeMesh->Draw(*shader);
    }

    for (int i = 0; i < Consts::NUM_FLOORS; i++) {
        float y = i * Consts::FLOOR_HEIGHT + Consts::FLOOR_HEIGHT / 2.0f;

        shader->setTexture("uTexture", wallTex, 0);

        glm::mat4 wall = glm::mat4(1.0f);
        wall = glm::translate(wall, glm::vec3(-Consts::HALLWAY_WIDTH / 2.0f, y, 0.0f));
        wall = glm::scale(wall, glm::vec3(0.1f, Consts::FLOOR_HEIGHT, Consts::HALLWAY_LENGTH));
        shader->setMat4("uM", wall);
        cubeMesh->Draw(*shader);

        wall = glm::mat4(1.0f);
        wall = glm::translate(wall, glm::vec3(Consts::HALLWAY_WIDTH / 2.0f, y, 0.0f));
        wall = glm::rotate(wall, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        wall = glm::scale(wall, glm::vec3(0.1f, Consts::FLOOR_HEIGHT, Consts::HALLWAY_LENGTH));
        shader->setMat4("uM", wall);
        cubeMesh->Draw(*shader);

        wall = glm::mat4(1.0f);
        wall = glm::translate(wall, glm::vec3(0.0f, y, Consts::HALLWAY_LENGTH / 2.0f));
        wall = glm::rotate(wall, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        wall = glm::scale(wall, glm::vec3(Consts::HALLWAY_WIDTH, Consts::FLOOR_HEIGHT, 0.1f));
        shader->setMat4("uM", wall);
        cubeMesh->Draw(*shader);

        float wallThickness = 0.075f;

        wall = glm::translate(glm::mat4(1.0f), glm::vec3(-2.0f, y, Consts::Z_WALL_POS));
        wall = glm::scale(wall, glm::vec3(2.0f, Consts::FLOOR_HEIGHT, wallThickness));
        shader->setMat4("uM", wall);
        cubeMesh->Draw(*shader);

        wall = glm::translate(glm::mat4(1.0f), glm::vec3(2.0f, y, Consts::Z_WALL_POS));
        wall = glm::scale(wall, glm::vec3(2.0f, Consts::FLOOR_HEIGHT, wallThickness));
        shader->setMat4("uM", wall);
        cubeMesh->Draw(*shader);

        unsigned int signTex = 0;

        if (i == 0) {
            signTex = basementButtonTexActive;
        } else {
            int texIndex = i - 1;
            if (texIndex >= 0 && texIndex < (int)floorButtonTexsActive.size()) {
                signTex = floorButtonTexsActive[texIndex];
            }
        }

        if (signTex != 0) {
			shader->setTexture("uTexture", signTex, 0);

            glm::mat4 floorSign = glm::mat4(1.0f);
            floorSign = glm::translate(floorSign, glm::vec3(1.3f, i * Consts::FLOOR_HEIGHT + 1.7f, Consts::Z_WALL_POS + 0.04f));
            floorSign = glm::scale(floorSign, glm::vec3(0.3f, 0.3f, 0.01f));

            shader->setMat4("uM", floorSign);
            cubeMesh->Draw(*shader);
        }

		// Fake elevator doors when elevator is not on this floor
        int playerFloor = (int)(player->pos.y / Consts::FLOOR_HEIGHT);
        int elevatorFloor = elevator->getCurrentFloor();

        bool elevatorHere = (elevatorFloor == playerFloor);

        bool doorsOpenOrOpening =
            elevator->getState() == Elevator::DOOR_OPEN ||
            elevator->getState() == Elevator::DOOR_OPENING ||
            elevator->getState() == Elevator::DOOR_CLOSING;

        bool doorsClosed = !doorsOpenOrOpening || elevator->getState() == Elevator::IDLE;


        if (i == playerFloor && !player->isInsideElevator &&
            (!elevatorHere || doorsClosed)) {

            shader->setTexture("uTexture", metalTex, 0);

            glm::mat4 fakeDoor = glm::mat4(1.0f);
            fakeDoor = glm::translate(fakeDoor, glm::vec3(0.0f, i * Consts::FLOOR_HEIGHT + 1.5f, Consts::Z_WALL_POS + 0.001f));
            fakeDoor = glm::scale(fakeDoor, glm::vec3(2.0f, Consts::FLOOR_HEIGHT, 0.08f));
            shader->setMat4("uM", fakeDoor);
            cubeMesh->Draw(*shader);
        }
    }

    if (player->isThirdPersonMode()) {
        shader->setBool("uUseLighting", true);

        glm::vec3 playerModelPos = player->getPlayerModelPosition();
        glm::mat4 playerModelMatrix = glm::mat4(1.0f);
        playerModelMatrix = glm::translate(playerModelMatrix, playerModelPos);

        glm::vec3 walkFront = glm::normalize(glm::vec3(player->front.x, 0.0f, player->front.z));
        float angle = atan2(walkFront.x, walkFront.z);
        playerModelMatrix = glm::rotate(playerModelMatrix, angle, glm::vec3(0.0f, 1.0f, 0.0f));

        playerModelMatrix = glm::scale(playerModelMatrix, glm::vec3(0.1f, 0.085f, 0.1f));

        shader->setMat4("uM", playerModelMatrix);
        playerModel->Draw(*shader);
    }

    elevator->render(*shader, *cubeMesh, metalTex, doorTex);

	// Inactive panel buttons
    shader->setBool("uUseLighting", false);

    for (int i = 0; i < panelButtons.size(); i++) {
        bool isActive = false;
        if (panelButtons[i].floorNumber == -1) {
            isActive = (activeButtons.find(-1) != activeButtons.end());
        } else if (panelButtons[i].floorNumber == -2) {
            isActive = (activeButtons.find(-2) != activeButtons.end());
        } else if (panelButtons[i].floorNumber == -3) {
            isActive = stopButtonActive;
        } else if (panelButtons[i].floorNumber == -4) {
            isActive = ventButtonActive;
        } else if (panelButtons[i].floorNumber == -5) {
            isActive = (activeButtons.find(-1) != activeButtons.end());
        } else if (panelButtons[i].floorNumber >= 0) {
            isActive = (activeButtons.find(panelButtons[i].floorNumber) != activeButtons.end());
        }

        if (!isActive) {
            glm::mat4 bModel = glm::mat4(1.0f);
            bModel = glm::translate(bModel, ePos + panelButtons[i].relativePos);
            bModel = glm::rotate(bModel, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            float btnRadius = panelButtons[i].radius;
            bModel = glm::scale(bModel, glm::vec3(0.001f, btnRadius, btnRadius));
            shader->setMat4("uM", bModel);
			shader->setTexture("uTexture", panelButtons[i].textureID, 0);
            cubeMesh->Draw(*shader);
        }
    }

	// Active panel buttons
    shader->setBool("uUseLighting", true);

    for (int i = 0; i < panelButtons.size(); i++) {
        bool isActive = false;

        if (panelButtons[i].floorNumber == -1) {
            isActive = (activeButtons.find(-1) != activeButtons.end());
        } else if (panelButtons[i].floorNumber == -2) {
            isActive = (activeButtons.find(-2) != activeButtons.end());
        } else if (panelButtons[i].floorNumber == -3) {
            isActive = stopButtonActive;
        } else if (panelButtons[i].floorNumber == -4) {
            isActive = ventButtonActive;
        } else if (panelButtons[i].floorNumber == -5) {
            isActive = (activeButtons.find(-1) != activeButtons.end());
        } else if (panelButtons[i].floorNumber >= 0) {
            isActive = (activeButtons.find(panelButtons[i].floorNumber) != activeButtons.end());
        }

        if (isActive) {
            glm::vec3 buttonWorldPos = ePos + panelButtons[i].relativePos;

            glm::mat4 bModel = glm::mat4(1.0f);
            bModel = glm::translate(bModel, buttonWorldPos);
            bModel = glm::rotate(bModel, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));
            float btnRadius = panelButtons[i].radius;
            bModel = glm::scale(bModel, glm::vec3(0.001f, btnRadius, btnRadius));
            shader->setMat4("uM", bModel);
			shader->setTexture("uTexture", panelButtons[i].textureActiveID, 0);
            cubeMesh->Draw(*shader);
        }
    }

	// Lamp in the elevator
    shader->setBool("uUseLighting", true);

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, lampPosInElevator);
    model = glm::rotate(model, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    model = glm::scale(model, glm::vec3(0.01f, 0.01f, 0.01f));
    shader->setMat4("uM", model);
    lampModel->Draw(*shader);

	// Plants and lamps in the hallway
    for (int i = 0; i < Consts::NUM_FLOORS; i++) {
        glm::vec3 lampPos = glm::vec3(-Consts::HALLWAY_WIDTH / 2.0f + 0.05f, i * Consts::FLOOR_HEIGHT + 2.2f, 0.0f);
        model = glm::mat4(1.0f);
        model = glm::translate(model, lampPos);
        model = glm::rotate(model, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(0.01f, 0.01f, 0.01f));
        shader->setMat4("uM", model);
        lampModel->Draw(*shader);

        model = glm::mat4(1.0f);
        Model* plant = nullptr;
        model = glm::translate(model, glm::vec3(Consts::HALLWAY_WIDTH / 2.0f - 1.0f, i * Consts::FLOOR_HEIGHT, Consts::HALLWAY_LENGTH / 2.0f - 1.0f));
        if (i % 3 == 0) {
            plant = plant1Model;
            model = glm::scale(model, glm::vec3(0.2f, 0.2f, 0.2f));
        } else if (i % 3 == 1) {
            plant = plant2Model;
            model = glm::scale(model, glm::vec3(1.0f, 1.0f, 1.0f));
        } else {
            plant = plant3Model;
            model = glm::scale(model, glm::vec3(0.02f, 0.02f, 0.02f));
        }

        shader->setMat4("uM", model);
        plant->Draw(*shader);
    }
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        if (!player->isInsideElevator) return;

        glm::vec3 rayOrigin = player->getCameraPosition();
        glm::vec3 rayDirection = player->front;

        glm::vec3 ePos = glm::vec3(0.0f, elevator->getY(), Consts::ELEVATOR_Z);
        int bestButtonIndex = -1;
        float bestDistance = 999.0f;
        float maxRaycastDistance = 5.0f;

        for (int i = 0; i < panelButtons.size(); i++) {
            glm::vec3 buttonWorldPos = ePos + panelButtons[i].relativePos;

            glm::vec3 toButton = buttonWorldPos - rayOrigin;
            float projectionLength = glm::dot(toButton, rayDirection);

            if (projectionLength < 0.0f || projectionLength > maxRaycastDistance)
                continue;

            glm::vec3 closestPoint = rayOrigin + rayDirection * projectionLength;
            float distanceToButton = glm::distance(closestPoint, buttonWorldPos);

            if (distanceToButton < panelButtons[i].radius * 1.5f) {
                if (projectionLength < bestDistance) {
                    bestDistance = projectionLength;
                    bestButtonIndex = i;
                }
            }
        }

        if (bestButtonIndex != -1) {
            Button3D& btn = panelButtons[bestButtonIndex];

            if (btn.floorNumber >= 0) {
                elevator->addFloorRequest(btn.floorNumber);
                activeButtons.insert(btn.floorNumber);
            } else {
                if (btn.floorNumber == -1 && (elevator->getState() != Elevator::State::MOVING_DOWN && elevator->getState() != Elevator::State::MOVING_UP)) {
                    elevator->openDoors();
                    activeButtons.insert(-1);
                } else if (btn.floorNumber == -2 && (elevator->getState() == Elevator::State::IDLE || elevator->getState() == Elevator::State::DOOR_OPEN || elevator->getState() == Elevator::State::DOOR_OPENING)) {
                    elevator->closeDoors();
                    activeButtons.insert(-2);
                } else if (btn.floorNumber == -3) {
                    elevator->emergencyStop();
                    stopButtonActive = true;
                } else if (btn.floorNumber == -4) {
                    ventButtonActive = !ventButtonActive;
                    elevator->setFanState(ventButtonActive);
                }
            }
        }
    }
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos) {
    player->handleMouse(xpos, ypos);
}

void processInput(GLFWwindow* window) {
    if (player->isInsideElevator) {
        player->pos.y = elevator->getY() + Consts::CAMERA_HEIGHT;
    }

    glm::vec3 oldPos = player->pos;
    player->update(window, deltaTime);

	// Button state management based on elevator state
    int currentFloor = elevator->getCurrentFloor();
    int elevatorState = elevator->getState();

    if (elevatorState == Elevator::State::DOOR_OPENING) {
        activeButtons.erase(currentFloor);
    }

    if (elevatorState == Elevator::State::DOOR_OPEN ||
        elevatorState == Elevator::State::MOVING_UP ||
        elevatorState == Elevator::State::MOVING_DOWN) {
        activeButtons.erase(-1);
    }

    if (elevatorState == Elevator::State::IDLE ||
        elevatorState == Elevator::State::MOVING_UP ||
        elevatorState == Elevator::State::MOVING_DOWN) {
        activeButtons.erase(-2);
    }

    if (stopButtonActive && (elevatorState == Elevator::State::MOVING_UP ||
        elevatorState == Elevator::State::MOVING_DOWN)) {
        stopButtonActive = false;
    }

	// Player position relative to elevator and doorway detection
    int playerFloor = (int)((player->pos.y + 0.5f) / Consts::FLOOR_HEIGHT);
    int elevatorFloor = (int)((elevator->getY() + 0.5f) / Consts::FLOOR_HEIGHT);
    bool elevatorHere = (playerFloor == elevatorFloor);

    bool playerInDoorway = false;
    if (elevatorHere && glm::abs(player->pos.x) < 0.95f) {
        if (player->pos.z < Consts::Z_WALL_POS + Consts::PLAYER_DOORWAY_DETECTION &&
            player->pos.z > Consts::Z_WALL_POS - Consts::PLAYER_DOORWAY_DETECTION) {
            playerInDoorway = true;
        }
    }

    if (playerInDoorway) {
        elevator->blockDoorClosing();
    } else {
        elevator->unblockDoorClosing();
    }

	// Wall collision and elevator boundaries
    if (player->isInsideElevator) {
        float elevatorBack = Consts::ELEVATOR_Z - 1.0f;
        bool hitWall = false;

        if (glm::abs(player->pos.x) > (0.95f - Consts::PLAYER_RADIUS - Consts::ELEVATOR_WALL_CLEARANCE))
            hitWall = true;

        if (player->pos.z < elevatorBack + Consts::PLAYER_RADIUS + Consts::ELEVATOR_WALL_CLEARANCE)
            hitWall = true;

        if (player->pos.z > Consts::Z_WALL_POS + Consts::PLAYER_ELEVATOR_EXIT) {
            if (elevator->getDoorOpenAmount() > 0.8f && elevatorHere) {
                player->isInsideElevator = false;
                player->setViewMode(true);
            } else {
                hitWall = true;
            }
        }

        if (hitWall) player->pos = oldPos;

    } else {
		// Hallway wall collision
        float wallLimitX = (Consts::HALLWAY_WIDTH / 2.0f) - Consts::HALLWAY_WALL_CLEARANCE;
        float wallLimitZFront = (Consts::HALLWAY_LENGTH / 2.0f) - Consts::HALLWAY_WALL_CLEARANCE;

        bool hitWall = false;

        if (glm::abs(player->pos.x) > wallLimitX) hitWall = true;
        if (player->pos.z > wallLimitZFront) hitWall = true;

        glm::vec3 plantPos = glm::vec3(Consts::HALLWAY_WIDTH / 2.0f - 1.0f, player->pos.y, Consts::HALLWAY_LENGTH / 2.0f - 1.0f);
		if (glm::distance(player->pos, plantPos) < (Consts::PLAYER_RADIUS + Consts::PLANT_RADIUS)) hitWall = true;


        float doorwayApproachDistance = Consts::HALLWAY_WALL_CLEARANCE;

        if (player->pos.z < Consts::Z_WALL_POS + doorwayApproachDistance) {
            if (glm::abs(player->pos.x) < 0.95f) {
                bool doorsOpen = elevator->getDoorOpenAmount() > 0.8f;

                if (doorsOpen && elevatorHere) {
                    if (player->pos.z < Consts::Z_WALL_POS + Consts::PLAYER_ELEVATOR_ENTRY) {
                        player->isInsideElevator = true;
                        player->setViewMode(false);
                    }
                } else {
                    if (player->pos.z < Consts::Z_WALL_POS + doorwayApproachDistance) {
                        hitWall = true;
                    }
                }
            } else {
                if (player->pos.z < Consts::Z_WALL_POS + doorwayApproachDistance) {
                    hitWall = true;
                }
            }
        }

        if (hitWall) player->pos = oldPos;
    }

    // Call elevator (C key)
    static bool cKeyPressed = false;
    if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS) {
        if (!cKeyPressed) {
            cKeyPressed = true;
            bool nearElevator = (glm::abs(player->pos.x) < 1.5f &&
                player->pos.z < Consts::Z_WALL_POS + 1.0f);
            if (nearElevator || player->isInsideElevator) {
                int currentFloor = (int)(player->pos.y / Consts::FLOOR_HEIGHT);
                elevator->addFloorRequest(currentFloor);
            }
        }
    } else {
        cKeyPressed = false;
    }

    // F1 - Depth test toggle
    static bool f1KeyPressed = false;
    if (glfwGetKey(window, GLFW_KEY_F1) == GLFW_PRESS) {
        if (!f1KeyPressed) {
            f1KeyPressed = true;
            depthTestEnabled = !depthTestEnabled;
            if (depthTestEnabled) glEnable(GL_DEPTH_TEST);
            else glDisable(GL_DEPTH_TEST);
        }
    } else {
        f1KeyPressed = false;
    }

    // F2 - Culling toggle
    static bool f2KeyPressed = false;
    if (glfwGetKey(window, GLFW_KEY_F2) == GLFW_PRESS) {
        if (!f2KeyPressed) {
            f2KeyPressed = true;
            cullFaceEnabled = !cullFaceEnabled;
            if (cullFaceEnabled) glEnable(GL_CULL_FACE);
            else glDisable(GL_CULL_FACE);
        }
    } else {
        f2KeyPressed = false;
    }
}

void prepareUi() {
    float uiQuadVertices[] = {
        -1.0f,  1.0f,  0.0f, 1.0f,
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f 
    };

    unsigned int uiQuadIndices[] = {
        0, 1, 2,
        0, 2, 3
    };

    glGenVertexArrays(1, &uiVAO);
    glGenBuffers(1, &uiVBO);
    glGenBuffers(1, &uiEBO);

    glBindVertexArray(uiVAO);

    glBindBuffer(GL_ARRAY_BUFFER, uiVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(uiQuadVertices), uiQuadVertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, uiEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(uiQuadIndices), uiQuadIndices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void drawUIElement(unsigned int textureID, float x, float y, float width, float height, float alpha) {
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    uiShader->use();
    uiShader->setFloat("uAlpha", alpha);

    glm::mat4 transform = glm::mat4(1.0f);
    transform = glm::translate(transform, glm::vec3(x + width, y + height, 0.0f));
    transform = glm::scale(transform, glm::vec3(width, height, 1.0f));
    uiShader->setMat4("uTransform", transform);

    uiShader->setTexture("uTexture", textureID, 0);


    glBindVertexArray(uiVAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
    
    if (depthTestEnabled) {
        glEnable(GL_DEPTH_TEST);
    }
}

int main() {
    if (!glfwInit()) return -1;

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "Elevator 3D", NULL, NULL);

    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glewInit();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    shader = new Shader("Shader/basic.vert", "Shader/basic.frag");
	uiShader = new Shader("Shader/ui.vert", "Shader/ui.frag");

    player = new Player(glm::vec3(0.0f, Consts::FLOOR_HEIGHT + 0.15f + Consts::CAMERA_HEIGHT, 2.0f)); // Prizemlje (sprat 0)
    elevator = new Elevator(2);

    auto cubeData = CubeData::getCubeData();
    auto& cubeVerts = cubeData.first;
    auto& cubeInds = cubeData.second;
    cubeMesh = new Mesh(cubeVerts, cubeInds, std::vector<Texture>());
    plant1Model = new Model("Models/Plants/01/plant1.obj");
    plant2Model = new Model("Models/Plants/02/plant2.obj");
    plant3Model = new Model("Models/Plants/03/plant3.obj");

    lampModel = new Model("Models/Lamp/lamp.obj");

	playerModel = new Model("Models/Player/person.obj");

    unsigned int nameplateTex = loadImageToTexture("Resources/nameplate.png");

    unsigned int floorTex = loadImageToTexture("Resources/floor.png");
    unsigned int wallTex = loadImageToTexture("Resources/walls.png");
    unsigned int metalTex = loadImageToTexture("Resources/metal.png");
    unsigned int ceilingTex = loadImageToTexture("Resources/ceiling.png");

    std::vector<unsigned int> floorButtonTexs;
    std::vector<unsigned int> floorButtonTexsActive;
    for (int i = 0; i <= 6; i++) {
        std::string path = "Resources/buttons/" + std::to_string(i) + ".png";
        std::string pathActive = "Resources/buttons/" + std::to_string(i) + "_active.png";
        floorButtonTexs.push_back(loadImageToTexture(path.c_str()));
        floorButtonTexsActive.push_back(loadImageToTexture(pathActive.c_str()));
    }

    unsigned int openButtonTex = loadImageToTexture("Resources/buttons/open.png");
    unsigned int openButtonTexActive = loadImageToTexture("Resources/buttons/open_active.png");

    unsigned int closeButtonTex = loadImageToTexture("Resources/buttons/close.png");
    unsigned int closeButtonTexActive = loadImageToTexture("Resources/buttons/close_active.png");

    unsigned int stopButtonTex = loadImageToTexture("Resources/buttons/stop.png");
    unsigned int stopButtonTexActive = loadImageToTexture("Resources/buttons/stop_active.png");

    unsigned int ventButtonTex = loadImageToTexture("Resources/buttons/vent.png");
    unsigned int ventButtonTexActive = loadImageToTexture("Resources/buttons/vent_active.png");

    unsigned int suterenButtonTex = loadImageToTexture("Resources/buttons/su.png");
    unsigned int suterenButtonTexActive = loadImageToTexture("Resources/buttons/su_active.png");

    createPanelButtons(floorButtonTexs, floorButtonTexsActive,
        openButtonTex, openButtonTexActive,
        closeButtonTex, closeButtonTexActive,
        stopButtonTex, stopButtonTexActive,
        ventButtonTex, ventButtonTexActive,
        suterenButtonTex, suterenButtonTexActive);

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);

    unsigned int cursorDefaultTex = loadImageToTexture("Resources/cursor.png");
    unsigned int cursorVentTex = loadImageToTexture("Resources/cursoractive.png");

	prepareUi();

    FrameLimiter limiter(Consts::TARGET_FPS);


    while (!glfwWindowShouldClose(window)) {
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        elevator->update(deltaTime);
        processInput(window);

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        int w, h;
        glfwGetWindowSize(window, &w, &h);
        glm::mat4 projection = glm::perspective(glm::radians(45.0f), (float)w / h, 0.1f, 100.0f);
        glm::mat4 view = player->getViewMatrix();

        drawScene(view, projection, floorTex, wallTex, metalTex, metalTex, ceilingTex, floorButtonTexsActive, suterenButtonTexActive);

        drawUIElement(nameplateTex, -1.0f, 1.0f - 2*Consts::NAMEPLATE_HEIGHT, Consts::NAMEPLATE_WIDTH, Consts::NAMEPLATE_HEIGHT, 0.7f);

		ventButtonActive = elevator->getFanOn();
        if (!player->isThirdPersonMode()) {
            if (ventButtonActive) {
                drawUIElement(cursorVentTex, -0.015f, -0.015f, 0.03f, 0.03f, 0.65f);
            } else {
                drawUIElement(cursorDefaultTex, -0.015f, -0.015f, 0.03f, 0.03f, 0.65f);
            }
        }

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) break;

        glfwSwapBuffers(window);
        glfwPollEvents();
        limiter.wait();
    }

    delete player;
    delete elevator;
    delete playerModel;
    delete cubeMesh;
    delete lampModel;
    delete plant1Model;
    delete plant2Model;
    delete plant3Model;
    delete shader;
    delete uiShader;
    glfwTerminate();
    return 0;
}