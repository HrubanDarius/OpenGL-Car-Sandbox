#include "Camera.hpp"

namespace gps {

    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp)
    {
        this->cameraPosition = cameraPosition;
        this->cameraTarget = cameraTarget;

        // direcția "în față" a camerei
        this->cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);

        // vectorul "dreapta" al camerei
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, cameraUp));

        // vectorul "sus" al camerei
        this->cameraUpDirection = glm::normalize(glm::cross(this->cameraRightDirection, this->cameraFrontDirection));
    }

    glm::mat4 Camera::getViewMatrix()
    {
        // returnează matricea de vizualizare
        return glm::lookAt(cameraPosition, cameraPosition + cameraFrontDirection, cameraUpDirection);
    }

    void Camera::move(MOVE_DIRECTION direction, float speed) {
        switch (direction) {
        case MOVE_FORWARD:
            cameraPosition += speed * cameraFrontDirection;
            cameraTarget += speed * cameraFrontDirection;
            break;
        case MOVE_BACKWARD:
            cameraPosition -= speed * cameraFrontDirection;
            cameraTarget -= speed * cameraFrontDirection;
            break;
        case MOVE_LEFT:
            cameraPosition -= speed * cameraRightDirection;
            cameraTarget -= speed * cameraRightDirection;
            break;
        case MOVE_RIGHT:
            cameraPosition += speed * cameraRightDirection;
            cameraTarget += speed * cameraRightDirection;
            break;
        case MOVE_UP:
            cameraPosition += speed * cameraUpDirection;
            cameraTarget += speed * cameraUpDirection;
            break;
        case MOVE_DOWN:
            cameraPosition -= speed * cameraUpDirection;
            cameraTarget -= speed * cameraUpDirection;
            break;
        }
    }


    void Camera::rotate(float pitch, float yaw)
    {
        // calculează noua direcție în funcție de unghiurile de rotație
        glm::vec3 front;
        front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.y = sin(glm::radians(pitch));
        front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

        // actualizează direcțiile camerei
        cameraFrontDirection = glm::normalize(front);
        cameraRightDirection = glm::normalize(glm::cross(cameraFrontDirection, glm::vec3(0.0f, 1.0f, 0.0f)));
        cameraUpDirection = glm::normalize(glm::cross(cameraRightDirection, cameraFrontDirection));

        // actualizează ținta
        cameraTarget = cameraPosition + cameraFrontDirection;
    }

    // Setează o poziție nouă pentru cameră
    void Camera::setCameraPosition(glm::vec3 newPos) {
        this->cameraPosition = newPos;
    }

    // Setează unde să privească camera și recalculează axele (Front, Right, Up)
    void Camera::setCameraTarget(glm::vec3 newTarget) {
        this->cameraTarget = newTarget;

        // Recalculăm direcția "în față" (Front) bazată pe noua țintă
        this->cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);

        // Recalculăm vectorul "dreapta" (Right)
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, glm::vec3(0.0f, 1.0f, 0.0f)));

        // Recalculăm vectorul "sus" (Up)
        this->cameraUpDirection = glm::normalize(glm::cross(this->cameraRightDirection, this->cameraFrontDirection));
    }

}
