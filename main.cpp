#if defined (__APPLE__)
    #define GLFW_INCLUDE_GLCOREARB
    #define GL_SILENCE_DEPRECATION
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp> //core glm functionality
#include <glm/gtc/matrix_transform.hpp> //glm extension for generating common transformation matrices
#include <glm/gtc/matrix_inverse.hpp> //glm extension for computing inverse matrices
#include <glm/gtc/type_ptr.hpp> //glm extension for accessing the internal data structure of glm types

#include "Window.h"
#include "Shader.hpp"
#include "Camera.hpp"
#include "Model3D.hpp"

#include <iostream>

// window
gps::Window myWindow;

// matrices
glm::mat4 model;
glm::mat4 view;
glm::mat4 projection;
glm::mat3 normalMatrix;

// light parameters
glm::vec3 lightDir;
glm::vec3 lightColor;

// shader uniform locations
GLint modelLoc;
GLint viewLoc;
GLint projectionLoc;
GLint normalMatrixLoc;
GLint lightDirLoc;
GLint lightColorLoc;

// camera
gps::Camera myCamera(
    glm::vec3(0.0f, 0.0f, 3.0f),
    glm::vec3(0.0f, 0.0f, -10.0f),
    glm::vec3(0.0f, 1.0f, 0.0f));

GLfloat cameraSpeed = 0.1f;

GLboolean pressedKeys[1024];

// models
gps::Model3D teapot;

gps::Model3D helmet; 

gps::Model3D house;

gps::Model3D terrain;

gps::Model3D carBody;
gps::Model3D wheelBL, wheelBR, wheelFL, wheelFR;

gps::Model3D drone;

gps::Model3D leaganFix;
gps::Model3D leaganMobil;

// Variabile pentru controlul masinii
glm::vec3 carPos = glm::vec3(0.0f, 0.0f, 0.0f);
float carYaw = 0.0f;          // Direcția masinii
float wheelRotation = 0.0f;   // Viteza de rotatie a rotilor (invartire)
float camDistance = 15.0f; // Distanta in spatele masinii
float camHeight = 5.0f;   // inaltimea deasupra masinii
bool useThirdPerson = false; // Pornim cu Free Cam
float steerAngle = 0.0f;       // Unghiul curent de virare al rotilor
float maxSteerAngle = 45.0f;   // Limita maxima de virare (grade)
float steerSpeed = 2.0f;       // cat de repede se misca rotile
float yawSensitivity = 0.15f;   // cat de mult afecteaza rotile directia masinii

float camYawOffset = 0.0f; // cat de mult am rotit camera cu q si e la masina
bool headlightsOn = true;

// --- VARIABILE PENTRU FIZICA MASINII ---
float currentSpeed = 0.0f;      // Viteza actuala (porneste de la 0)
float maxSpeed = 0.3f;          // Viteza maxima
float acceleration = 0.001f;   // (dupa greutate)
float friction = 0.0006f;     
float brakingForce = 0.001f;    
GLfloat angle;

// shaders
gps::Shader myBasicShader;

bool firstMouse = true;
float lastX = 400, lastY = 300; // Mijlocul ecranului
float yaw = -90.0f, pitch = 0.0f; //axe mouse

float scale = 1.0f;

//LUMINA LA DRONA
GLint lightPosLoc;
GLint pointLightColorLoc;

glm::vec3 lightPos = glm::vec3(0.0f, 1.0f, 2.0f); // pozitia becului
glm::vec3 pointLightColor = glm::vec3(1.0f, 0.5f, 0.0f); // o lumina portocalie/calda


//cerinta 5 UMBRE (shadow mapping)
gps::Shader depthShader;
GLuint shadowMapFBO;
GLuint depthMapTexture;
const unsigned int SHADOW_WIDTH = 4096, SHADOW_HEIGHT = 4096;

//skybox vars
GLuint skyboxVAO, skyboxVBO;
GLuint cubemapTexture;
gps::Shader skyboxShader;

float skyboxVertices[] = {
    // spate
    -100.0f,  100.0f, -100.0f,
    -100.0f, -100.0f, -100.0f,
     100.0f, -100.0f, -100.0f,
     100.0f, -100.0f, -100.0f,
     100.0f,  100.0f, -100.0f,
    -100.0f,  100.0f, -100.0f,

    // st
    -100.0f, -100.0f,  100.0f,
    -100.0f, -100.0f, -100.0f,
    -100.0f,  100.0f, -100.0f,
    -100.0f,  100.0f, -100.0f,
    -100.0f,  100.0f,  100.0f,
    -100.0f, -100.0f,  100.0f,

    // dr
     100.0f, -100.0f, -100.0f,
     100.0f, -100.0f,  100.0f,
     100.0f,  100.0f,  100.0f,
     100.0f,  100.0f,  100.0f,
     100.0f,  100.0f, -100.0f,
     100.0f, -100.0f, -100.0f,

     // fata
     -100.0f, -100.0f,  100.0f,
     -100.0f,  100.0f,  100.0f,
      100.0f,  100.0f,  100.0f,
      100.0f,  100.0f,  100.0f,
      100.0f, -100.0f,  100.0f,
     -100.0f, -100.0f,  100.0f,

     // sus
     -100.0f,  100.0f, -100.0f,
      100.0f,  100.0f, -100.0f,
      100.0f,  100.0f,  100.0f,
      100.0f,  100.0f,  100.0f,
     -100.0f,  100.0f,  100.0f,
     -100.0f,  100.0f, -100.0f,

     // jos
     -100.0f, -100.0f, -100.0f,
     -100.0f, -100.0f,  100.0f,
      100.0f, -100.0f, -100.0f,
      100.0f, -100.0f, -100.0f,
     -100.0f, -100.0f,  100.0f,
      100.0f, -100.0f,  100.0f
};

//ceata
float fogDensity = 0.01f; // val de start

//animatie prezentare
bool startTour = false;
float tourAngle = 0.0f;
//o sa revin la ea, o salvam
glm::vec3 initialCameraPos = glm::vec3(0.0f, 2.0f, 5.5f);


//structura pentru coliziuni
struct AABB {
    glm::vec3 min;
    glm::vec3 max;
};

//obiectele care vor avea coliziuni
AABB houseHitbox;
AABB teapotHitbox;
AABB swingHitbox;
AABB helmetHitbox;

//----------------------------------FUNCTII-----------------------------------------

bool checkCollision(AABB a, AABB b) { //verifica daca 2 cutii se ating
    return (a.min.x <= b.max.x && a.max.x >= b.min.x) &&
        (a.min.y <= b.max.y && a.max.y >= b.min.y) &&
        (a.min.z <= b.max.z && a.max.z >= b.min.z);
}
bool showHitboxes = false;

void updateThirdPersonCamera() {//pt camera third person deasupra masinii
    float totalYaw = carYaw + camYawOffset;  //camYawOffset se controleaza prin q si e

    // Folosim camDistance și camHeight (variabilele globale)
    float camX = carPos.x - sin(glm::radians(totalYaw)) * camDistance;
    float camZ = carPos.z - cos(glm::radians(totalYaw)) * camDistance;
    float camY = carPos.y + camHeight;

    myCamera.setCameraPosition(glm::vec3(camX, camY, camZ)); //din camera.cpp
    myCamera.setCameraTarget(carPos + glm::vec3(0, 1.0f, 0));
}


float getTerrainHeight(float x, float z) { //calculeaza inaltimea exacta (y) a unui triunghi de pe teren ca sa i-o dau la masina, la o coordonata x si z a masinii

    auto& vertices = terrain.meshes[0].vertices;  //luam primul indice si varf al terenului
    auto& indices = terrain.meshes[0].indices;

    glm::mat4 modelGround = glm::scale(glm::mat4(1.0f), glm::vec3(0.0015f, 0.0015f, 0.0015f)); //transformam punctele in world space

    for (unsigned int i = 0; i < indices.size(); i += 3) { //cate 1 triunghi al terenului pe rand
        //cele 3 puncte ale triunghiului curent * modelGround sa obtinem coord lor reale in world space
        glm::vec4 a4 = modelGround * glm::vec4(vertices[indices[i]].Position, 1.0f);
        glm::vec4 b4 = modelGround * glm::vec4(vertices[indices[i + 1]].Position, 1.0f);
        glm::vec4 c4 = modelGround * glm::vec4(vertices[indices[i + 2]].Position, 1.0f);

        glm::vec3 a(a4);
        glm::vec3 b(b4);
        glm::vec3 c(c4);

        // Verificam daca punctul (x, z) se afla în proiectia 2D a triunghiului pe planul XZ
        // Folosim un algoritm de coordonate baricentrice
        float det = (b.z - c.z) * (a.x - c.x) + (c.x - b.x) * (a.z - c.z);
        float l1 = ((b.z - c.z) * (x - c.x) + (c.x - b.x) * (z - c.z)) / det; //ponderile fiecarui colt al triungh asupra punctului
        float l2 = ((c.z - a.z) * (x - c.x) + (a.x - c.x) * (z - c.z)) / det;
        float l3 = 1.0f - l1 - l2;

        // Daca l1 l2 l3 sunt toate intre 0 si 1 (pozitive aici) punctul este in triunghi
        if (l1 >= 0 && l2 >= 0 && l3 >= 0) {
            // returnam inaltimea interpolata
            return l1 * a.y + l2 * b.y + l3 * c.y;
        }
    }
    return 0.0f; // daca nu gasim niciun triunghi
}


GLenum glCheckError_(const char *file, int line)
{
	GLenum errorCode;
	while ((errorCode = glGetError()) != GL_NO_ERROR) {
		std::string error;
		switch (errorCode) {
            case GL_INVALID_ENUM:
                error = "INVALID_ENUM";
                break;
            case GL_INVALID_VALUE:
                error = "INVALID_VALUE";
                break;
            case GL_INVALID_OPERATION:
                error = "INVALID_OPERATION";
                break;
            case GL_OUT_OF_MEMORY:
                error = "OUT_OF_MEMORY";
                break;
            case GL_INVALID_FRAMEBUFFER_OPERATION:
                error = "INVALID_FRAMEBUFFER_OPERATION";
                break;
        }
		std::cout << error << " | " << file << " (" << line << ")" << std::endl;
	}
	return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

void windowResizeCallback(GLFWwindow* window, int width, int height) {
	fprintf(stdout, "Window resized! New width: %d , and height: %d\n", width, height);
	//TODO
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }
    //Cerinta 3
    if (key == GLFW_KEY_1 && action == GLFW_PRESS) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // Solid
    }
    if (key == GLFW_KEY_2 && action == GLFW_PRESS) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); // Wireframe
    }
    if (key == GLFW_KEY_3 && action == GLFW_PRESS) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_POINT); // Punct
    }

	if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS) {
            pressedKeys[key] = true;
        } else if (action == GLFW_RELEASE) {
            pressedKeys[key] = false;
        }
    }
    if (key == GLFW_KEY_V && action == GLFW_PRESS) { //camera tour
        startTour = !startTour;
        if (startTour) {
            std::cout << "Camera Tour: ON" << std::endl;
        }
        else {
            std::cout << "Camera Tour: OFF" << std::endl;
        }
    }

    if (key == GLFW_KEY_C && action == GLFW_PRESS) {
        if (useThirdPerson) {
            //iesire third person
            glm::vec3 front = myCamera.getCameraFrontDirection();

            // sincronizam unghiurile intre free cam si third person
            pitch = glm::degrees(asin(front.y));
            yaw = glm::degrees(atan2(front.z, front.x));
            firstMouse = true;
            useThirdPerson = false;
        }
        else {
            //intrare third person
            useThirdPerson = true;
            updateThirdPersonCamera();
        }
    }
    if (key == GLFW_KEY_B && action == GLFW_PRESS) showHitboxes = !showHitboxes;
    if (key == GLFW_KEY_H && action == GLFW_PRESS) headlightsOn = !headlightsOn;
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    if (startTour || useThirdPerson) return; //ignoram mouse-ul in timpul prezentarii

    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // inversat deoarece coordonatele y merg de jos în sus
    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    // limitam rotatia pe verticala nu se dea peste cap camera
    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    myCamera.rotate(pitch, yaw);


    // actualizam matricea view in shader
    view = myCamera.getViewMatrix();
    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
}
void processCameraMovement() {
    if (startTour) return; //ingora toate tastele in timpul prezentarii

	if (pressedKeys[GLFW_KEY_W]) {
		myCamera.move(gps::MOVE_FORWARD, cameraSpeed);
        view = myCamera.getViewMatrix();
        myBasicShader.useShaderProgram();
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
	}

	if (pressedKeys[GLFW_KEY_S]) {
		myCamera.move(gps::MOVE_BACKWARD, cameraSpeed);
        view = myCamera.getViewMatrix();
        myBasicShader.useShaderProgram();
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
	}

	if (pressedKeys[GLFW_KEY_A]) {
		myCamera.move(gps::MOVE_LEFT, cameraSpeed);
        view = myCamera.getViewMatrix();
        myBasicShader.useShaderProgram();
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
	}

	if (pressedKeys[GLFW_KEY_D]) {
		myCamera.move(gps::MOVE_RIGHT, cameraSpeed);
        view = myCamera.getViewMatrix();
        myBasicShader.useShaderProgram();
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
        normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
	}

    if (pressedKeys[GLFW_KEY_Q]) { //pentru ceainic
        angle -= 1.0f;
        model = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0, 1, 0));
        normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
    }

    if (pressedKeys[GLFW_KEY_E]) {
        angle += 1.0f;
        model = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0, 1, 0));
        normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
    }
    if (pressedKeys[GLFW_KEY_UP]) { //sageata sus pt marire ceainic
        scale += 0.01f;
    }
    if (pressedKeys[GLFW_KEY_DOWN]) { //sageata jos pe micsorare ceainic
        scale -= 0.01f;
    }

    //DRONA
    if (pressedKeys[GLFW_KEY_J]) {
        lightPos.x -= 0.1f;
        //glUniform3fv(lightPosLoc, 1, glm::value_ptr(lightPos));  pt ca le mutam unde shaderul e activ
    }
    if (pressedKeys[GLFW_KEY_L]) {
        lightPos.x += 0.1f;
        //glUniform3fv(lightPosLoc, 1, glm::value_ptr(lightPos));
    }
}


void processCarMovement() {
    if (startTour) return;

    float camRotationSpeed = 1.0f;

    //1. LOGICA DE FIZICA: ACCELERARE,  FRANARE,  FRECARE

    if (pressedKeys[GLFW_KEY_W]) {
        currentSpeed += acceleration;
        if (currentSpeed > maxSpeed) currentSpeed = maxSpeed;
    }
    else if (pressedKeys[GLFW_KEY_S]) {
        currentSpeed -= brakingForce;
        if (currentSpeed < -maxSpeed / 2.0f) currentSpeed = -maxSpeed / 2.0f; // marsarierul e mai incet
    }
    else {
        //cand nu apasam nimic -> frecare
        if (currentSpeed > 0) {
            currentSpeed -= friction;
            if (currentSpeed < 0) currentSpeed = 0;
        }
        else if (currentSpeed < 0) {
            currentSpeed += friction;
            if (currentSpeed > 0) currentSpeed = 0;
        }
    }

    //2. DIRECTIE SI POZITIE
    if (pressedKeys[GLFW_KEY_A]) {
        steerAngle += steerSpeed;
        if (steerAngle > maxSteerAngle) steerAngle = maxSteerAngle;
    }
    else if (pressedKeys[GLFW_KEY_D]) {
        steerAngle -= steerSpeed;
        if (steerAngle < -maxSteerAngle) steerAngle = -maxSteerAngle;
    }
    else {
        // rotile revin la centru inapoi
        if (steerAngle > 0) steerAngle -= steerSpeed * 0.5f;
        if (steerAngle < 0) steerAngle += steerSpeed * 0.5f;
        if (abs(steerAngle) < steerSpeed) steerAngle = 0.0f;
    }

    //rotatia masinii in functie de viteza
    carYaw += steerAngle * currentSpeed * yawSensitivity;

    //3. COLIZIUNI

    //urmatoarea pozitie
    glm::vec3 nextPos = carPos;
    nextPos.x += sin(glm::radians(carYaw)) * currentSpeed;
    nextPos.z += cos(glm::radians(carYaw)) * currentSpeed;
    nextPos.y = getTerrainHeight(nextPos.x, nextPos.z); //cu y-ul terenului

    //hitbox patrat
    AABB carHitbox;
    float safetySize = 1.5f;

    carHitbox.min = nextPos - glm::vec3(safetySize, 0.0f, safetySize);
    carHitbox.max = nextPos + glm::vec3(safetySize, 1.5f, safetySize);

    //verificare coliziune cu toate obiectele ce au hitbox
    bool collisionDetected = false;
    if (checkCollision(carHitbox, houseHitbox)) collisionDetected = true;
    if (checkCollision(carHitbox, teapotHitbox)) collisionDetected = true;
    if (checkCollision(carHitbox, swingHitbox)) collisionDetected = true;
    if (checkCollision(carHitbox, helmetHitbox)) collisionDetected = true;

    if (!collisionDetected) {
        // daca nu e coliziune
        carPos = nextPos;                       // mutam masina la noua pozitie
        wheelRotation += currentSpeed * 100.0f;  // invaritim rotile proportional cu viteza
    }
    else {
        // daca s-a lovit, oprim masina
        currentSpeed = 0.0f;
    }

    // 4. CAMERA MASINII

    if (pressedKeys[GLFW_KEY_Q]) camYawOffset += camRotationSpeed;
    if (pressedKeys[GLFW_KEY_E]) camYawOffset -= camRotationSpeed;

    if (pressedKeys[GLFW_KEY_R]) camDistance += 0.1f;
    if (pressedKeys[GLFW_KEY_F]) camDistance -= 0.1f;

    if (pressedKeys[GLFW_KEY_T]) camHeight += 0.1f;
    if (pressedKeys[GLFW_KEY_G]) camHeight -= 0.1f;

    //limitari
    if (camDistance < 2.0f) camDistance = 2.0f;
    if (camHeight < 1.0f) camHeight = 1.0f;

    // reset camera
    if (pressedKeys[GLFW_KEY_X]) camYawOffset = 0.0f;

    // refresh
    if (camYawOffset > 360.0f) camYawOffset -= 360.0f;
    if (camYawOffset < -360.0f) camYawOffset += 360.0f;

    //punem si y-ul la final
    float currentGroundY = getTerrainHeight(carPos.x, carPos.z);
    carPos.y = currentGroundY;
}

//pt skybox
GLuint loadCubemap(std::vector<std::string> faces) { //incarcare textura cubemap (imbraca interiorul unui cub cu 6 imagini)
    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

    int width, height, nrChannels;
    for (unsigned int i = 0; i < faces.size(); i++) { //parcurge in ordine cele 6 imagini
        unsigned char* data = stbi_load(faces[i].c_str(), &width, &height, &nrChannels, 3);//foloseste stb_image
        if (data) {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);
            stbi_image_free(data);
        }
        else {
            std::cout << "Skybox tex failed to load at path: " << faces[i] << std::endl;
            stbi_image_free(data);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    return textureID;
}

//pt animatie prezentare
void updateCameraTour() {
    if (startTour) {
        tourAngle += 0.005f; //viteza de rotatie

        // coordonatele casei (rotim in jurul ei)
        glm::vec3 housePos = glm::vec3(-10.0f, -2.0f, 5.0f);

        float radius = 20.0f; //distanta camerei fata de casa
        float height = 7.5f; //inaltimea

        float camX = housePos.x + sin(tourAngle) * radius;
        float camZ = housePos.z + cos(tourAngle) * radius;
        float camY = housePos.y + height;

        //actualizam matricea view
        view = glm::lookAt(glm::vec3(camX, camY, camZ), housePos, glm::vec3(0.0f, 1.0f, 0.0f));

        // trimitem matricea catre shader
        myBasicShader.useShaderProgram();
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    }
}

void initOpenGLWindow() {
    myWindow.Create(1024, 768, "OpenGL Project Core");
}


void setWindowCallbacks() {
	glfwSetWindowSizeCallback(myWindow.getWindow(), windowResizeCallback);
    glfwSetKeyCallback(myWindow.getWindow(), keyboardCallback);
    glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback);
    glfwSetInputMode(myWindow.getWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void initOpenGLState() {
	glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
	glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);
    glEnable(GL_FRAMEBUFFER_SRGB);
	glEnable(GL_DEPTH_TEST); // enable depth-testing
	glDepthFunc(GL_LESS); // depth-testing interprets a smaller value as "closer"
	glEnable(GL_CULL_FACE); // cull face
	glCullFace(GL_BACK); // cull back face
	glFrontFace(GL_CCW); // GL_CCW for counter clock-wise
}

//pt shadow mapping
void initShadows() {
    glGenFramebuffers(1, &shadowMapFBO);
    glGenTextures(1, &depthMapTexture);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMapTexture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void initModels() {
    teapot.LoadModel("models/teapot/teapot20segUT.obj");

    helmet.LoadModel("models/helmet/Helmet.obj");

    house.LoadModel("models/house/Cottage_FREE.obj");
    
    terrain.LoadModel("models/terrain/terrain.obj");

    carBody.LoadModel("models/car/car_body.obj");
    wheelBL.LoadModel("models/car/car_wheel_back_left.obj");
    wheelBR.LoadModel("models/car/car_wheel_back_right.obj");
    wheelFL.LoadModel("models/car/car_wheel_front_left.obj");
    wheelFR.LoadModel("models/car/car_wheel_front_right.obj");

    drone.LoadModel("models/drone/Drone_obj.obj");

    leaganFix.LoadModel("models/swing/leagan_fix.obj");
    leaganMobil.LoadModel("models/swing/leagan_mobil.obj");


}

void initShaders() {
    myBasicShader.loadShader("shaders/basic.vert", "shaders/basic.frag");
    depthShader.loadShader("shaders/depthShader.vert", "shaders/depthShader.frag");
    //skybox-ul se init la initSkybox
}

void initUniforms() {//initializeaza pipeline-ul grafic prin configurarea matricilor fundamentale de transformare si a parametrilor de iluminare.
	myBasicShader.useShaderProgram();

    // create model matrix for teapot
    model = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));
	modelLoc = glGetUniformLocation(myBasicShader.shaderProgram, "model");

	// get view matrix for current camera
	view = myCamera.getViewMatrix();
	viewLoc = glGetUniformLocation(myBasicShader.shaderProgram, "view");
	// send view matrix to shader
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    // compute normal matrix for teapot
    normalMatrix = glm::mat3(glm::inverseTranspose(view*model));
	normalMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix");

	// create projection matrix
	projection = glm::perspective(glm::radians(45.0f),
                               (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height,
                               0.1f, 1000.0f); //far plane = 1000
	projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection");
	// send projection matrix to shader
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));	

	//set the light direction (direction towards the light)
	lightDir = glm::vec3(-2.0f, 2.0f, -0.5f);
	lightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightDir");
	// send light dir to shader
	glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDir));

	//set light color
	lightColor = glm::vec3(0.3f, 0.3f, 0.3f); //white light
	lightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightColor");
	// send light color to shader
	glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

    //Cerinta 2
    lightPosLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightPos");
    glUniform3fv(lightPosLoc, 1, glm::value_ptr(lightPos));

    pointLightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "pointLightColor");
    glUniform3fv(pointLightColorLoc, 1, glm::value_ptr(pointLightColor));
}

void initSkybox() {
    skyboxShader.loadShader("shaders/skybox.vert", "shaders/skybox.frag");

    glGenVertexArrays(1, &skyboxVAO);
    glGenBuffers(1, &skyboxVBO);
    glBindVertexArray(skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

    //ordinea exacta
    std::vector<std::string> faces = {
        "skybox/px.png",
        "skybox/nx.png",
        "skybox/py.png",
        "skybox/ny.png",
        "skybox/pz.png",
        "skybox/nz.png"
    };
    cubemapTexture = loadCubemap(faces);
}


void renderTeapot(gps::Shader shader) {
    shader.useShaderProgram();
    model = glm::mat4(1.0f);
    model = glm::translate(model, glm::vec3(-5.0f, -1.5f, 0.0f));
    model = glm::rotate(model, glm::radians(angle), glm::vec3(0, 1, 0));
    model = glm::scale(model, glm::vec3(scale));

    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

    // Trimitem normalMatrix doar pentru shaderul principal
    if (shader.shaderProgram == myBasicShader.shaderProgram) {
        normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
        glUniformMatrix3fv(glGetUniformLocation(shader.shaderProgram, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMatrix));
    }
    teapot.Draw(shader);
}

void renderHouse(gps::Shader shader) {
    shader.useShaderProgram();
    glm::mat4 modelHouse = glm::mat4(1.0f);
    modelHouse = glm::translate(modelHouse, glm::vec3(-10.0f, -2.0f, 5.0f));
    modelHouse = glm::scale(modelHouse, glm::vec3(0.5f));

    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelHouse));

    if (shader.shaderProgram == myBasicShader.shaderProgram) {
        glm::mat3 normalMatrixHouse = glm::mat3(glm::inverseTranspose(view * modelHouse));
        glUniformMatrix3fv(glGetUniformLocation(shader.shaderProgram, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMatrixHouse));
    }
    house.Draw(shader);
}


void renderHelmet(gps::Shader shader) {
    shader.useShaderProgram();
    float t = glfwGetTime();
    glm::mat4 modelHelmet = glm::mat4(1.0f);
    modelHelmet = glm::translate(modelHelmet, glm::vec3(-10.0f, -1.5f, 0.0f));
    modelHelmet = glm::translate(modelHelmet, glm::vec3(0.0f, sin(t) * 0.2f, 0.0f));
    modelHelmet = glm::rotate(modelHelmet, t * glm::radians(45.0f), glm::vec3(0, 1, 0));
    modelHelmet = glm::scale(modelHelmet, glm::vec3(0.05f));

    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelHelmet));

    if (shader.shaderProgram == myBasicShader.shaderProgram) {
        glm::mat3 normalMatrixHelmet = glm::mat3(glm::inverseTranspose(view * modelHelmet));
        glUniformMatrix3fv(glGetUniformLocation(shader.shaderProgram, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMatrixHelmet));
    }
    helmet.Draw(shader);
}

void renderTerrain(gps::Shader shader) {
    shader.useShaderProgram();
    glDisable(GL_CULL_FACE);
    glm::mat4 modelGround = glm::mat4(1.0f);
    modelGround = glm::translate(modelGround, glm::vec3(0.0f, 0.0f, 0.0f));
    modelGround = glm::scale(modelGround, glm::vec3(0.0015f, 0.0015f, 0.0015f));

    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelGround));

    if (shader.shaderProgram == myBasicShader.shaderProgram) {
        glm::mat3 normalMatrixGround = glm::mat3(glm::inverseTranspose(view * modelGround));
        glUniformMatrix3fv(glGetUniformLocation(shader.shaderProgram, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMatrixGround));
    }
    terrain.Draw(shader);
    glEnable(GL_CULL_FACE);
}

void renderCar(gps::Shader shader) {
    shader.useShaderProgram();
    GLint modelLoc = glGetUniformLocation(shader.shaderProgram, "model");
    GLint colorLoc = glGetUniformLocation(shader.shaderProgram, "diffuseColor");
    GLint useTexLoc = glGetUniformLocation(shader.shaderProgram, "useTexture");

    glUniform1i(useTexLoc, 0);

    glm::mat4 modelBase = glm::translate(glm::mat4(1.0f), carPos); //dupa matricea asta se misca toate componentele masinii
    modelBase = glm::rotate(modelBase, glm::radians(carYaw), glm::vec3(0, 1, 0));

    //setam culoarea de aici, pt ca nu merge din mtl
    glUniform3f(colorLoc, 1.0f, 0.0f, 0.0f);
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelBase));
    carBody.Draw(shader);

    //si pentru roti
    glUniform3f(colorLoc, 0.2f, 0.2f, 0.2f);

    gps::Model3D* wheels[4] = { &wheelFL, &wheelFR, &wheelBL, &wheelBR };
    glm::vec3 wheelOffsets[4] = {
        glm::vec3(0.8f, 0.35f, 1.2f), //pozitie roti
        glm::vec3(-0.8f, 0.35f, 1.2f),
        glm::vec3(0.8f, 0.35f, -1.2f),
        glm::vec3(-0.8f, 0.35f, -1.2f)
    };

    for (int i = 0; i < 4; i++) {
        glm::mat4 modelWheel = modelBase;
        modelWheel = glm::translate(modelWheel, wheelOffsets[i]);

        // viram doar pt rotile din fata i = 0,1
        if (i < 2) {
            modelWheel = glm::rotate(modelWheel, glm::radians(steerAngle), glm::vec3(0, 1, 0));
        }

        // invartirea rotilor aplicam pe toate 4
        modelWheel = glm::rotate(modelWheel, glm::radians(wheelRotation), glm::vec3(1, 0, 0));

        glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(modelWheel));
        wheels[i]->Draw(shader);
    }
}

//pt shadow mapping
glm::mat4 getLightSpaceTrMatrix() {//creeaza o camera virtuala in poz soarelui sa faca o harta de adancimi
    glm::mat4 lightProjection = glm::ortho(-30.0f, 30.0f, -30.0f, 30.0f, 0.1f, 100.0f);
    glm::mat4 lightView = glm::lookAt(lightDir * 30.0f, glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    return lightProjection * lightView;
}

void renderDebugBox(AABB box, gps::Shader shader, glm::vec3 color) {//desenare cutii debug
    shader.useShaderProgram();

    //cele 8 colturi ale cutiei
    glm::vec3 c1 = box.min;
    glm::vec3 c2 = glm::vec3(box.max.x, box.min.y, box.min.z);
    glm::vec3 c3 = glm::vec3(box.max.x, box.min.y, box.max.z);
    glm::vec3 c4 = glm::vec3(box.min.x, box.min.y, box.max.z);
    glm::vec3 c5 = glm::vec3(box.min.x, box.max.y, box.min.z);
    glm::vec3 c6 = glm::vec3(box.max.x, box.max.y, box.min.z);
    glm::vec3 c7 = box.max;
    glm::vec3 c8 = glm::vec3(box.min.x, box.max.y, box.max.z);

    // muchiile cutiei
    float vertices[] = {
        c1.x, c1.y, c1.z, c2.x, c2.y, c2.z,
        c2.x, c2.y, c2.z, c3.x, c3.y, c3.z,
        c3.x, c3.y, c3.z, c4.x, c4.y, c4.z,
        c4.x, c4.y, c4.z, c1.x, c1.y, c1.z,
        c5.x, c5.y, c5.z, c6.x, c6.y, c6.z,
        c6.x, c6.y, c6.z, c7.x, c7.y, c7.z,
        c7.x, c7.y, c7.z, c8.x, c8.y, c8.z,
        c8.x, c8.y, c8.z, c5.x, c5.y, c5.z,
        c1.x, c1.y, c1.z, c5.x, c5.y, c5.z,
        c2.x, c2.y, c2.z, c6.x, c6.y, c6.z,
        c3.x, c3.y, c3.z, c7.x, c7.y, c7.z,
        c4.x, c4.y, c4.z, c8.x, c8.y, c8.z
    };

    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(glm::mat4(1.0f)));
    glUniform3fv(glGetUniformLocation(shader.shaderProgram, "diffuseColor"), 1, glm::value_ptr(color));
    glUniform1i(glGetUniformLocation(shader.shaderProgram, "useTexture"), 0);

    GLuint debugVBO, debugVAO;
    glGenVertexArrays(1, &debugVAO);
    glGenBuffers(1, &debugVBO);
    glBindVertexArray(debugVAO);
    glBindBuffer(GL_ARRAY_BUFFER, debugVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

    glDrawArrays(GL_LINES, 0, 24);//24 pucnte= 12 linii

    //curatam memoria temporara
    glDeleteVertexArrays(1, &debugVAO);
    glDeleteBuffers(1, &debugVBO);
}

void renderDrone(gps::Shader shader) {
    shader.useShaderProgram();
    glm::mat4 modelDrone = glm::mat4(1.0f);

    // Poz drona EXACT la coordonatele luminii punctuale
    modelDrone = glm::translate(modelDrone, lightPos);
    modelDrone = glm::scale(modelDrone, glm::vec3(3.0f));
    modelDrone = glm::rotate(modelDrone, glm::radians(90.0f), glm::vec3(0, 1, 0));
    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelDrone));
    if (shader.shaderProgram == myBasicShader.shaderProgram) {
        glm::mat3 normalMatrixDrone = glm::mat3(glm::inverseTranspose(view * modelDrone));
        glUniformMatrix3fv(glGetUniformLocation(shader.shaderProgram, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMatrixDrone));
    }

    drone.Draw(shader);
}

void renderSwing(gps::Shader shader) {
    shader.useShaderProgram();

    // luam locatiile pt culoare si textura
    GLint colorLoc = glGetUniformLocation(shader.shaderProgram, "diffuseColor");
    GLint useTexLoc = glGetUniformLocation(shader.shaderProgram, "useTexture");

    // activam modul fara textura, pentru ca nu merge textura
    glUniform1i(useTexLoc, 0);
    // setam culoarea
    glUniform3f(colorLoc, 0.65f, 0.35f, 0.15f);

    //partea fixa
    glm::mat4 modelFix = glm::mat4(1.0f);
    modelFix = glm::translate(modelFix, glm::vec3(-16.0f, -2.4f, 13.0f));
    modelFix = glm::scale(modelFix, glm::vec3(0.5f));

    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelFix));

    if (shader.shaderProgram == myBasicShader.shaderProgram) {
        glm::mat3 normalMatrixFix = glm::mat3(glm::inverseTranspose(view * modelFix));
        glUniformMatrix3fv(glGetUniformLocation(shader.shaderProgram, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMatrixFix));
    }
    leaganFix.Draw(shader);


    //partea mobila
    glm::mat4 modelMobil = modelFix;//aceeasi poz ca si partea fixa

    //animatia
    float time = (float)glfwGetTime();
    float maxAngle = 20.0f;
    float speed = 2.5f;
    float swingAngle = maxAngle * sin(time * speed);

    modelMobil = glm::rotate(modelMobil, glm::radians(swingAngle), glm::vec3(0.0f, 0.0f, 1.0f));

    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(modelMobil));

    if (shader.shaderProgram == myBasicShader.shaderProgram) {
        glm::mat3 normalMatrixMobil = glm::mat3(glm::inverseTranspose(view * modelMobil));
        glUniformMatrix3fv(glGetUniformLocation(shader.shaderProgram, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMatrixMobil));
    }
    leaganMobil.Draw(shader);
}


void renderScene() {
    //1. Depth Pass pt generare umbre (scena care o vede soarele practic)
    depthShader.useShaderProgram();
    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glClear(GL_DEPTH_BUFFER_BIT);

    glm::mat4 lightSpaceTrMatrix = getLightSpaceTrMatrix();
    glUniformMatrix4fv(glGetUniformLocation(depthShader.shaderProgram, "lightSpaceTrMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceTrMatrix));

    renderTeapot(depthShader);
    renderHelmet(depthShader);
    renderHouse(depthShader);
    renderTerrain(depthShader);
    renderCar(depthShader);
    renderDrone(depthShader);
    renderSwing(depthShader);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    updateCameraTour();

    // 2. Scena reala pe care o vede utilizatorul
    glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    myBasicShader.useShaderProgram();

    // alegem matricea view corecta
    if (!startTour) {
        view = myCamera.getViewMatrix();
    }
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    GLint useTexLoc = glGetUniformLocation(myBasicShader.shaderProgram, "useTexture");
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "fogDensity"), fogDensity);
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "lightPos"), 1, glm::value_ptr(lightPos));
    glUniformMatrix4fv(glGetUniformLocation(myBasicShader.shaderProgram, "lightSpaceTrMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceTrMatrix));
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "viewPos"), 1, glm::value_ptr(myCamera.cameraPosition));
    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    glUniform1i(glGetUniformLocation(myBasicShader.shaderProgram, "shadowMap"), 3);

    // farurile masinii in world space
    glm::vec3 headLightPosWorld = carPos + glm::vec3(sin(glm::radians(carYaw)) * 1.8f, 0.8f, cos(glm::radians(carYaw)) * 1.8f);
    glm::vec3 headLightDirWorld = glm::normalize(glm::vec3(sin(glm::radians(carYaw)), -0.2f, cos(glm::radians(carYaw))));

    //transformam in eye space pt calcule corecte in shader
    glm::vec3 headLightPosEye = glm::vec3(view * glm::vec4(headLightPosWorld, 1.0f));
    glm::vec3 headLightDirEye = glm::normalize(glm::vec3(view * glm::vec4(headLightDirWorld, 0.0f)));

    //trm la shader
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightPos"), 1, glm::value_ptr(headLightPosEye));
    glUniform3fv(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightDir"), 1, glm::value_ptr(headLightDirEye));
    if (headlightsOn) { //apasare tasta h
        glUniform3f(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightColor"), 1.0f, 1.0f, 1.0f);
    }
    else {
        glUniform3f(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightColor"), 0.0f, 0.0f, 0.0f);

    }
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightCutoff"), glm::cos(glm::radians(12.5f)));
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightOuterCutoff"), glm::cos(glm::radians(17.5f)));

    //atenuare lumini masina
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightConstant"), 1.0f);
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightLinear"), 0.045f);
    glUniform1f(glGetUniformLocation(myBasicShader.shaderProgram, "spotLightQuadratic"), 0.0075f);

    glUniform1i(useTexLoc, 1);
    renderTeapot(myBasicShader);
    renderHelmet(myBasicShader);
    renderHouse(myBasicShader);
    renderTerrain(myBasicShader);
    renderCar(myBasicShader);
    renderDrone(myBasicShader);
    renderSwing(myBasicShader);

    //hitbox
    if (showHitboxes) {
        renderDebugBox(houseHitbox, myBasicShader, glm::vec3(0.0f, 1.0f, 0.0f));//verde
        renderDebugBox(teapotHitbox, myBasicShader, glm::vec3(0.0f, 0.0f, 1.0f));//albastru ..
        renderDebugBox(swingHitbox, myBasicShader, glm::vec3(1.0f, 0.0f, 0.0f));
        renderDebugBox(helmetHitbox, myBasicShader, glm::vec3(1.0f, 0.0f, 1.0f));

        AABB currentCarBox;
        float safetySize = 2.0f; //hitbox masina = cutie
        currentCarBox.min = carPos - glm::vec3(safetySize, 0.0f, safetySize);
        currentCarBox.max = carPos + glm::vec3(safetySize, 2.0f, safetySize);
        renderDebugBox(currentCarBox, myBasicShader, glm::vec3(1.0f, 1.0f, 0.0f)); //galben
    }

    //3. Skybox-ul
    skyboxShader.useShaderProgram();
    glDepthFunc(GL_LEQUAL);
    glm::mat4 viewNoTranslation = glm::mat4(glm::mat3(view));
    glUniformMatrix4fv(glGetUniformLocation(skyboxShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(viewNoTranslation));
    glUniformMatrix4fv(glGetUniformLocation(skyboxShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

    glBindVertexArray(skyboxVAO);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
    glDepthFunc(GL_LESS);
}

void cleanup() {
    myWindow.Delete();
    //cleanup code for your own data
}

int main(int argc, const char * argv[]) {

    try {
        initOpenGLWindow();
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    initOpenGLState();
	initModels();
	initShaders();
	initUniforms();
    initShadows();
    initSkybox();
    setWindowCallbacks();

    swingHitbox.min = glm::vec3(-16.5f, -2.4f, 11.0f);
    swingHitbox.max = glm::vec3(-15.5f, 1.0f, 15.0f);

    helmetHitbox.min = glm::vec3(-10.5f, -1.8f, -0.5f);
    helmetHitbox.max = glm::vec3(-9.5f, -1.0f, 0.5f);

    houseHitbox.min = glm::vec3(-12.8f, -2.0f, 1.5f); //stanga - jos - spate
    houseHitbox.max = glm::vec3(-7.0f, 3.0f, 7.5f);  // dreapta - sus - fata

    teapotHitbox.min = glm::vec3(-5.6f, -1.5f, -0.6f);
    teapotHitbox.max = glm::vec3(-4.5f, 0.0f, 0.6f);

    carPos.y = getTerrainHeight(carPos.x, carPos.z); //setam masina pe teren

	glCheckError();
	// application loop
	while (!glfwWindowShouldClose(myWindow.getWindow())) {

        if (!startTour) { //doar daca nu suntem in tour verificam restul
            if (useThirdPerson) {
                processCarMovement();
                updateThirdPersonCamera();
            }
            else {
                processCameraMovement();
            }
        }

	    renderScene();

		glfwPollEvents();
		glfwSwapBuffers(myWindow.getWindow());

		glCheckError();
	}

	cleanup();

    return EXIT_SUCCESS;
}
