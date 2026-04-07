#define _USE_MATH_DEFINES
#include <cmath>
#include <iostream>
#include <glm/gtc/matrix_transform.hpp>
#include "Camera.h"
#include "MatrixStack.h"

Camera::Camera() :
	aspect(1.0f),
	fovy((float)(45.0 * M_PI / 180.0)),
	znear(0.1f),
	zfar(1000.0f),
	position(0.0f, 1.5f, 5.0f), // start above ground, pulled back
	yaw(0.0f),
	pitch(0.0f),
	mouseDown(false),
	rfactor(0.005f),
	speed(0.2f)
{
}

Camera::~Camera() {}

void Camera::mouseClicked(float x, float y, bool shift, bool ctrl, bool alt)
{
	mousePrev.x = x;
	mousePrev.y = y;
	if (shift) {
		state = Camera::TRANSLATE;
	}
	else if (ctrl) {
		state = Camera::SCALE;
	}
	else {
		state = Camera::ROTATE;
	}
}

void Camera::mouseMoved(float x, float y)
{
	glm::vec2 mouseCurr(x, y);
	glm::vec2 dv = mouseCurr - mousePrev;
	switch (state) {
	case Camera::ROTATE:
	{
		yaw += rfactor * dv.x;;
		pitch -= rfactor * dv.y;
		float limit = (float)(60.0 * M_PI / 180.0);
		if (pitch > limit) pitch = limit;
		if (pitch < -limit) pitch = -limit;
		break;
	}
	case Camera::TRANSLATE:
		position.x -= 0.01f * dv.x;
		position.y += 0.01f * dv.y;
		break;
	case Camera::SCALE:
		position.z *= (1.0f - 0.005f * dv.y);
		break;
	}
	mousePrev = mouseCurr;
}

// Forward direction based on yaw only (no pitch, so WASD stays horizontal)
static glm::vec3 getForward(float yaw)
{
	return glm::normalize(glm::vec3(sin(yaw), 0.0f, -cos(yaw)));
}

void Camera::moveForward(float dt)
{
	position += speed * getForward(yaw);  
}

void Camera::moveBackward(float dt)
{
	position -= speed * getForward(yaw);  
}

void Camera::moveLeft(float dt)
{
	glm::vec3 right = glm::cross(getForward(yaw), glm::vec3(0, 1, 0));
	position -= speed * right;  
}

void Camera::moveRight(float dt)
{
	glm::vec3 right = glm::cross(getForward(yaw), glm::vec3(0, 1, 0));
	position += speed * right;  
}

void Camera::zoomIn()
{
	float minFovy = (float)(4.0 * M_PI / 180.0);
	fovy -= (float)(2.0 * M_PI / 180.0);
	if (fovy < minFovy) fovy = minFovy;
}

void Camera::zoomOut()
{
	float maxFovy = (float)(114.0 * M_PI / 180.0);
	fovy += (float)(2.0 * M_PI / 180.0);
	if (fovy > maxFovy) fovy = maxFovy;
}

void Camera::applyProjectionMatrix(std::shared_ptr<MatrixStack> P) const
{
	P->multMatrix(glm::perspective(fovy, aspect, znear, zfar));
}

void Camera::applyViewMatrix(std::shared_ptr<MatrixStack> MV) const
{
	// Forward direction includes pitch for the look target
	glm::vec3 forward(
		sin(yaw) * cos(pitch),
		sin(pitch),
		-cos(yaw) * cos(pitch)
	);

	glm::vec3 target = position + forward;
	glm::vec3 up(0.0f, 1.0f, 0.0f);

	MV->multMatrix(glm::lookAt(position, target, up));
}

glm::mat4 Camera::getViewMatrix() const {
	// This creates the matrix that moves the world relative to the camera
	return glm::lookAt(position, position + getCameraForward(), glm::vec3(0, 1, 0));
}