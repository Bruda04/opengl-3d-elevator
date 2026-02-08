#pragma once
namespace Consts {
	constexpr int TARGET_FPS = 75;

	constexpr float NAMEPLATE_WIDTH = 0.3f;
	constexpr float NAMEPLATE_HEIGHT = 0.15f;

	constexpr int NUM_FLOORS = 8;
	constexpr int BASEMENT_FLOOR = 0;
	constexpr int GROUND_FLOOR = 1;
	constexpr float FLOOR_HEIGHT = 3.0f;
	constexpr float HALLWAY_WIDTH = 6.0f;
	constexpr float HALLWAY_LENGTH = 10.0f;
	constexpr float Z_WALL_POS = -5.0f;
	constexpr float ELEVATOR_Z = -5.0f;

	constexpr float ELEVATOR_MOVE_SPEED = 3.0f;
	constexpr float ELEVATOR_DOOR_SPEED = 0.8f;
	constexpr float ELEVATOR_DOOR_OPEN_TIME = 5.0f;

	constexpr float CAMERA_HEIGHT = 1.5f;
	constexpr float CAMERA_DISTANCE = 3.0f;
	constexpr float PLAYER_SPEED = 5.0f;

	constexpr float PLAYER_RADIUS = 0.3f;
	constexpr float PLAYER_DOORWAY_DETECTION = 0.5f;
	constexpr float PLAYER_ELEVATOR_ENTRY = -0.15f;
	constexpr float PLAYER_ELEVATOR_EXIT = 0.25f;

	constexpr float ELEVATOR_WALL_CLEARANCE = 0.05f;

	constexpr float HALLWAY_WALL_CLEARANCE = 0.65f;

	constexpr float PLANT_RADIUS = 0.5f;
}