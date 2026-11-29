#include "camera.h"

#define  GLM_FORCE_RADIANS
#include "graphics/glm/glm/gtc/matrix_transform.hpp"

#include <QKeyEvent>
#include <iostream>

#include <QtCore/qnamespace.h>

static std::ostream &operator<<(std::ostream &os, const glm::vec3 &v) {
	for(int y=0; y<3; ++y) {
		os<<v[y]<<" ";
	}
	return os;
}

Camera::Camera() {
	reset();
    _speed = 0.12f;
}

void Camera::reset() {
	_combined   = _projection = _view = glm::mat4(1.0f);
	_position   = glm::vec3(0,0,0);
	_lookat_dir = glm::vec3(0,0,-1);
	_up         = glm::vec3(0,1,0);

    _pitch_deg        = 0;
    _yaw_deg          = -90.0f;
    _mouse_lastX      = 0;
    _mouse_lastY      = 0;
    _first_mouse_call = true;

}

void Camera::update() {
	_combined = _projection * _view;  
}

const glm::mat4& Camera::CP() const {
	return _combined;
}

void Camera::set_camera(const glm::vec3 &position, const glm::vec3 &target, const glm::vec3 &up){
	_position = position;
	_up = up;

	_lookat_dir = glm::normalize(target - _position);

	_view = camera_setting(_position,_lookat_dir+_position,_up);

    _pitch_deg = 0;
    _yaw_deg   = -90.0f;

	update();
}

glm::mat4 Camera::camera_setting(const glm::vec3 &position, const glm::vec3 &target, const glm::vec3 &up) {

	glm::mat4 V = glm::lookAt(position,target,up);

	return V;
}

const glm::mat4& Camera::view() const {
	return _view;
}

void Camera::set_perspective(float FOVDeg, float width, float height, float znear, float zfar) {
	_projection = perspective_projection(FOVDeg,width,height,znear,zfar);
	update();
}

glm::mat4 Camera::perspective_projection(float FOVDeg, float width, float height, float znear, float zfar) {
	assert(zfar > znear);
	assert(width>0);
	assert(height>0);

  glm::mat4 p = glm::perspective(
    	glm::radians(FOVDeg),
    	width/height,
    	znear, 
    	zfar);

	return p;
}

const glm::mat4& Camera::projection() const {
	return _projection;
}

void Camera::set_speed(float speed) {
	_speed = speed;
}

const float& Camera::speed() const {
	return _speed;
}

bool Camera::onSpecialKeyboard(int key) {
	glm::vec3 tmp;

	// Lo spostamento in avanti/indietro avviene nella direzione
	// di lookat.

	// Lo spostamento a sinistra o a destra avviene nella direzione dell'asse
	// identificato dal prodotto vettoriale tra up e lookat.

	switch (key) {
    case Qt::Key_Up:
        _position += (_lookat_dir * _speed);
    break;

    case Qt::Key_Down:
        _position -= (_lookat_dir * _speed);
    break;
		
    case Qt::Key_Left:
        tmp = glm::cross(_up,_lookat_dir);
        tmp = glm::normalize(tmp);
        _position += (tmp * _speed);
    break;
		
    case Qt::Key_Right:
        tmp = glm::cross(_lookat_dir,_up);
        tmp = glm::normalize(tmp);
        _position += (_speed * tmp);
    break;

    default:
        return false;
    break;
}

	_view = camera_setting(_position, _position + _lookat_dir, _up);
	update();

	return true;
}

bool Camera::onMouse(int x, int y) {
    if (_first_mouse_call)
    {
        _mouse_lastX = x;
        _mouse_lastY = y;
        _first_mouse_call = false;
    }

    float xoffset = x - _mouse_lastX;
    float yoffset = _mouse_lastY - y;

    _mouse_lastX = x;
    _mouse_lastY = y;

    if (xoffset == 0 && yoffset == 0) return false;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    _yaw_deg   += xoffset;
    _pitch_deg += yoffset;

    if (_pitch_deg > 89.0f)  _pitch_deg = 89.0f;
    if (_pitch_deg < -89.0f) _pitch_deg = -89.0f;

    glm::vec3 direction;
    direction.x = cos(glm::radians(_yaw_deg)) * cos(glm::radians(_pitch_deg));
    direction.y = sin(glm::radians(_pitch_deg));
    direction.z = sin(glm::radians(_yaw_deg)) * cos(glm::radians(_pitch_deg));
    _lookat_dir = glm::normalize(direction);

    _view = camera_setting(_position, _position + _lookat_dir, _up);
    update();

    return true;
}

void Camera::set_mouse_init_position(int x, int y) {
    _mouse_lastX = x;
    _mouse_lastY = y;
}
