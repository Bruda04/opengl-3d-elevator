#ifndef ELEVATOR_H
#define ELEVATOR_H

#include <GL/glew.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <queue>

class Shader;
class Mesh;

class Elevator {
public:
    enum State { IDLE, DOOR_OPENING, DOOR_OPEN, DOOR_CLOSING, MOVING_UP, MOVING_DOWN };

    Elevator(int startFloor);
    void update(float deltaTime);
    void render(Shader& shader, Mesh& cubeMesh, unsigned int metalTex, unsigned int doorTex);
    void addFloorRequest(int floor);
    void openDoors();
    void closeDoors();
    void emergencyStop();

    glm::vec3 getPosition() const { return glm::vec3(0.0f, yPosition, 0.0f); }
    float getY() const { return yPosition; }
    float getDoorOpenAmount() const { return doorOpenAmount; }
    int getCurrentFloor() const { return currentFloor; }
    int getState() const { return static_cast<int>(state); }
    void blockDoorClosing() { doorBlocked = true; }
    void unblockDoorClosing() { doorBlocked = false; }
    bool isDoorBlocked() const { return doorBlocked; }
    void setFanState(bool on) { fanOn = on; }
    bool getFanOn() const { return fanOn; }

private:
    int currentFloor;
    float yPosition;
    State state;
    float doorOpenAmount;
    float doorTimer;
    std::queue<int> floorQueue;
    bool doorBlocked = false;
    bool doorExtended = false;
    bool fanOn = false;
};

#endif