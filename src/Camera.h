#pragma once
#ifndef CAMERA_H
#define CAMERA_H
#include <memory>
#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
class MatrixStack;

class Camera
{
public:
	enum {
		ROTATE = 0,
		TRANSLATE,
		SCALE
	};

	Camera();
	virtual ~Camera();

	void setInitDistance(float z) { position.z = std::abs(z); } // start pulled back
	void setAspect(float a) { aspect = a; }

	// Mouse handling for yaw/pitch
	void mouseClicked(float x, float y, bool shift, bool ctrl, bool alt);
	void mouseMoved(float x, float y);

	// WASD translation
	void moveForward(float dt);
	void moveBackward(float dt);
	void moveLeft(float dt);
	void moveRight(float dt);

	// Zoom
	void zoomIn();
	void zoomOut();

	void applyProjectionMatrix(std::shared_ptr<MatrixStack> P) const;
	void applyViewMatrix(std::shared_ptr<MatrixStack> MV) const;

	glm::vec3 getPosition() const { return position; }
	glm::vec3 getCameraForward() const {
		return glm::vec3(sin(yaw) * cos(pitch), sin(pitch), -cos(yaw) * cos(pitch));
	}
	float getFovy() const { return fovy; }
	glm::mat4 getViewMatrix() const;
	

private:
	float aspect;
	float fovy;
	float znear;
	float zfar;

	glm::vec3 position;
	float yaw;   // left/right, controlled by mouse X
	float pitch; // up/down, controlled by mouse Y

	glm::vec2 mousePrev;
	bool mouseDown;
	float rfactor; // mouse sensitivity
	float speed;   // movement speed
	int state;
	float tfactor;
	float sfactor;
	glm::vec2 rotations;
};
#endif