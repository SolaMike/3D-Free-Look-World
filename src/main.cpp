#include <cassert>
#include <cstring>
#define _USE_MATH_DEFINES
#include <cmath>
#include <iostream>
#include <vector>
#include < memory >
#include <climits> 
#include <cfloat>
#include <algorithm>
#include <string>

#define GLEW_STATIC
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#include "Camera.h"
#include "GLSL.h"
#include "MatrixStack.h"
#include "Program.h"
#include "Shape.h"
#include "Texture.h"



using namespace std;

GLFWwindow* window; // Main application window
string RESOURCE_DIR = "./"; // Where the resources are loaded from
int TASK = 1;
bool OFFLINE = false;
bool topDownActive = false;

struct Object {
	shared_ptr<Shape> shape;
	glm::vec3 position;
	float scale;
	glm::vec3 color; // random kd
	float minY;
};

shared_ptr<Camera> camera;
//shared_ptr<Program> prog;


shared_ptr<Program> progNormal;
shared_ptr<Program> progBlinn;


shared_ptr<Program> progSilhouette;

shared_ptr<Program> progCel;

shared_ptr<Shape> bunnyShape;
shared_ptr<Shape> teapotShape;
shared_ptr<Shape> sphereShape;
vector<Object> objects;

shared_ptr<Program> progGround;
shared_ptr<Texture> groundTexture;

shared_ptr<Shape> frustumShape;

GLuint groundPosID;
GLuint groundNorID;
GLuint groundTexID;
glm::vec3 lightPosWorld(5.0f, 5.0f, 5.0f); // world-space light

bool keyToggles[256] = { false }; // only for English keyboards

// This function is called when a GLFW error occurs
static void error_callback(int error, const char* description)
{
	cerr << description << endl;
}

// This function is called when a key is pressed
static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods)
{
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
		glfwSetWindowShouldClose(window, GL_TRUE);
	}
}

// This function is called when the mouse is clicked
static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods)
{
	// Get the current mouse position.
	double xmouse, ymouse;
	glfwGetCursorPos(window, &xmouse, &ymouse);
	// Get current window size.
	int width, height;
	glfwGetWindowSize(window, &width, &height);
	if (action == GLFW_PRESS) {
		bool shift = (mods & GLFW_MOD_SHIFT) != 0;
		bool ctrl = (mods & GLFW_MOD_CONTROL) != 0;
		bool alt = (mods & GLFW_MOD_ALT) != 0;
		camera->mouseClicked((float)xmouse, (float)ymouse, shift, ctrl, alt);
	}
}

// This function is called when the mouse moves
static void cursor_position_callback(GLFWwindow* window, double xmouse, double ymouse)
{
	int state = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT);
	if (state == GLFW_PRESS) {
		camera->mouseMoved((float)xmouse, (float)ymouse);
	}
}

static void char_callback(GLFWwindow* window, unsigned int key)
{
	keyToggles[key] = !keyToggles[key];
	keyToggles[key] = !keyToggles[key];

	switch (key) {
	case 'w': 
		camera->moveForward(1.0f);  
		break;
	case 's': 
		camera->moveBackward(1.0f); 
		break;
	case 'a': 
		camera->moveLeft(1.0f);     
		break;
	case 'd': 
		camera->moveRight(1.0f);    
		break;
	case 'z': 
		camera->zoomIn();           
		break;
	case 'Z': 
		camera->zoomOut();          
		break;
	case 't':
		topDownActive = !topDownActive;
		break;
	}
	

}

// If the window is resized, capture the new size and reset the viewport
static void resize_callback(GLFWwindow* window, int width, int height)
{
	glViewport(0, 0, width, height);
}

// https://lencerf.github.io/post/2019-09-21-save-the-opengl-rendering-to-image-file/
static void saveImage(const char* filepath, GLFWwindow* w)
{
	int width, height;
	glfwGetFramebufferSize(w, &width, &height);
	GLsizei nrChannels = 3;
	GLsizei stride = nrChannels * width;
	stride += (stride % 4) ? (4 - stride % 4) : 0;
	GLsizei bufferSize = stride * height;
	std::vector<char> buffer(bufferSize);
	glPixelStorei(GL_PACK_ALIGNMENT, 4);
	glReadBuffer(GL_BACK);
	glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, buffer.data());
	stbi_flip_vertically_on_write(true);
	int rc = stbi_write_png(filepath, width, height, nrChannels, buffer.data(), stride);
	if (rc) {
		cout << "Wrote to " << filepath << endl;
	}
	else {
		cout << "Couldn't write to " << filepath << endl;
	}
}

// This function is called once to initialize the scene and OpenGL
static void init()
{

	glfwSetTime(0.0);
	glClearColor(0.1f, 0.02f, 0.02f, 1.0f);
	glEnable(GL_DEPTH_TEST);

	camera = make_shared<Camera>();
	camera->setInitDistance(20.0f);

	// Load each OBJ ONCE
	bunnyShape = make_shared<Shape>();
	bunnyShape->loadMesh(RESOURCE_DIR + "bunny.obj");
	bunnyShape->init();

	teapotShape = make_shared<Shape>();
	teapotShape->loadMesh(RESOURCE_DIR + "teapot.obj");
	teapotShape->init();

	sphereShape = make_shared<Shape>();
	sphereShape->loadMesh(RESOURCE_DIR + "sphere.obj");
	sphereShape->init();

	frustumShape = make_shared<Shape>();
	frustumShape->loadMesh(RESOURCE_DIR + "Frustrum.obj");
	frustumShape->init();

	// Get min Y for each mesh so objects sit on ground
	float bunnyMinY = bunnyShape->getMinY(); // you may need to implement this
	float teapotMinY = teapotShape->getMinY();

	

	// Populate 100+ objects in a grid with random offset
	srand(42);
	int gridSize = 10; // 10x10 = 100 objects
	float spacing = 3.0f;
	for (int i = 0; i < gridSize; i++) {
		for (int j = 0; j < gridSize; j++) {
			Object obj;
			// Alternate between bunny and teapot
			bool isBunny = (i + j) % 2 == 0;
			obj.shape = isBunny ? bunnyShape : teapotShape;
			float minY = isBunny ? bunnyMinY : teapotMinY;

			// Random offset
			float rx = ((rand() % 100) / 100.0f - 0.5f) * spacing * 0.5f;
			float rz = ((rand() % 100) / 100.0f - 0.5f) * spacing * 0.5f;
			float x = (i - gridSize / 2) * spacing + rx;
			float z = (j - gridSize / 2) * spacing + rz;

			// Set ALL fields BEFORE pushing
			obj.position = glm::vec3(x, 0.0f, z); // y handled at draw time
			obj.minY = minY;                        // store for grounding math
			obj.scale = 1.0f;

			// Random color for kd
			float r = (rand() % 100) / 100.0f;
			float g = (rand() % 100) / 100.0f;
			float b = (rand() % 100) / 100.0f;
			obj.color = glm::vec3(r, g, b);

			objects.push_back(obj); // push AFTER everything is set
		}
	}
	


	// Set up Blinn-Phong shader (reuse from A3)
	progBlinn = make_shared<Program>();
	progBlinn->setShaderNames(RESOURCE_DIR + "blinn_vert.glsl",
		RESOURCE_DIR + "blinn_frag.glsl");
	progBlinn->init();
	progBlinn->addAttribute("aPos");
	progBlinn->addAttribute("aNor");
	progBlinn->addUniform("P");
	progBlinn->addUniform("MV");
	progBlinn->addUniform("MVit");
	progBlinn->addUniform("lightPos");   // single light now
	progBlinn->addUniform("lightColor");
	progBlinn->addUniform("ka");
	progBlinn->addUniform("kd");
	progBlinn->addUniform("ks");
	progBlinn->addUniform("s");

	// Load ground texture
	groundTexture = make_shared<Texture>();
	groundTexture->setFilename(RESOURCE_DIR + "magma_texture.jpg");
	groundTexture->init();
	groundTexture->setUnit(0);
	groundTexture->setWrapModes(GL_REPEAT, GL_REPEAT);

	// Ground shader
	progGround = make_shared<Program>();
	progGround->setShaderNames(RESOURCE_DIR + "ground_vert.glsl",
		RESOURCE_DIR + "ground_frag.glsl");
	progGround->init();
	progGround->addAttribute("aPos");
	progGround->addAttribute("aNor");
	progGround->addAttribute("aTex");
	progGround->addUniform("P");
	progGround->addUniform("MV");
	progGround->addUniform("MVit");
	progGround->addUniform("lightPos");
	progGround->addUniform("lightColor");
	progGround->addUniform("ka");
	progGround->addUniform("ks");
	progGround->addUniform("s");
	progGround->addUniform("texture0");

	// Ground geometry
	vector<float> groundPos = {
		-50.0f, 0.0f, -50.0f,
		 50.0f, 0.0f, -50.0f,
		 50.0f, 0.0f,  50.0f,
		-50.0f, 0.0f, -50.0f,
		 50.0f, 0.0f,  50.0f,
		-50.0f, 0.0f,  50.0f
	};
	vector<float> groundNor = {
		0,1,0, 0,1,0, 0,1,0,
		0,1,0, 0,1,0, 0,1,0
	};
	// Texture coords - repeat texture 10 times across ground
	vector<float> groundTex = {
		0.0f,  0.0f,
		10.0f, 0.0f,
		10.0f, 10.0f,
		0.0f,  0.0f,
		10.0f, 10.0f,
		0.0f,  10.0f
	};

	glGenBuffers(1, &groundPosID);
	glBindBuffer(GL_ARRAY_BUFFER, groundPosID);
	glBufferData(GL_ARRAY_BUFFER, groundPos.size() * sizeof(float), groundPos.data(), GL_STATIC_DRAW);

	glGenBuffers(1, &groundNorID);
	glBindBuffer(GL_ARRAY_BUFFER, groundNorID);
	glBufferData(GL_ARRAY_BUFFER, groundNor.size() * sizeof(float), groundNor.data(), GL_STATIC_DRAW);

	glGenBuffers(1, &groundTexID);
	glBindBuffer(GL_ARRAY_BUFFER, groundTexID);
	glBufferData(GL_ARRAY_BUFFER, groundTex.size() * sizeof(float), groundTex.data(), GL_STATIC_DRAW);

	glBindBuffer(GL_ARRAY_BUFFER, 0);
}

static void drawScene(shared_ptr<MatrixStack> MV, shared_ptr<Program> prog, float t)
{
	// Draw all objects
	for (auto& obj : objects) {
		MV->pushMatrix();

		float s = 1.0f + 0.5f * sinf(t);
		float groundedY = -obj.minY * s;

		MV->translate(glm::vec3(obj.position.x, groundedY, obj.position.z));
		MV->scale(s, s, s);

		glUniformMatrix4fv(prog->getUniform("MV"), 1, GL_FALSE,
			glm::value_ptr(MV->topMatrix()));
		glm::mat4 MVit = glm::transpose(glm::inverse(MV->topMatrix()));
		glUniformMatrix4fv(prog->getUniform("MVit"), 1, GL_FALSE,
			glm::value_ptr(MVit));
		glUniform3fv(prog->getUniform("kd"), 1,
			glm::value_ptr(obj.color));

		obj.shape->draw(prog);
		MV->popMatrix();
	}

	// Draw sun
	MV->pushMatrix();
	MV->translate(lightPosWorld);
	MV->scale(0.3f, 0.3f, 0.3f);
	glUniformMatrix4fv(prog->getUniform("MV"), 1, GL_FALSE,
		glm::value_ptr(MV->topMatrix()));
	glm::mat4 MVit = glm::transpose(glm::inverse(MV->topMatrix()));
	glUniformMatrix4fv(prog->getUniform("MVit"), 1, GL_FALSE,
		glm::value_ptr(MVit));
	glUniform3fv(prog->getUniform("ka"), 1,
		glm::value_ptr(glm::vec3(1.0f, 1.0f, 0.0f)));
	glUniform3fv(prog->getUniform("kd"), 1,
		glm::value_ptr(glm::vec3(0.0f, 0.0f, 0.0f)));
	glUniform3fv(prog->getUniform("ks"), 1,
		glm::value_ptr(glm::vec3(0.0f, 0.0f, 0.0f)));
	sphereShape->draw(prog);
	MV->popMatrix();

	// Reset material
	glUniform3fv(prog->getUniform("ka"), 1,
		glm::value_ptr(glm::vec3(0.2f, 0.2f, 0.2f)));
	glUniform3fv(prog->getUniform("ks"), 1,
		glm::value_ptr(glm::vec3(0.5f, 0.5f, 0.5f)));
	glUniform1f(prog->getUniform("s"), 50.0f);
}

// This function is called every frame to draw the scene.
static void render()
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	int width, height;
	glfwGetFramebufferSize(window, &width, &height);
	if (height == 0) height = 1;
	camera->setAspect((float)width / (float)height);
	float aspect = (float)width / (float)height;
	float t = (float)glfwGetTime();

	auto P = make_shared<MatrixStack>();
	auto MV = make_shared<MatrixStack>();

	//MAIN VIEWPORT 
	glViewport(0, 0, width, height);
	P->pushMatrix();
	camera->applyProjectionMatrix(P);
	MV->pushMatrix();
	camera->applyViewMatrix(MV);

	glm::vec4 lightCam = MV->topMatrix() * glm::vec4(lightPosWorld, 1.0f);
	glm::vec3 lightPosCam = glm::vec3(lightCam);

	progBlinn->bind();
	glUniformMatrix4fv(progBlinn->getUniform("P"), 1, GL_FALSE,
		glm::value_ptr(P->topMatrix()));
	glUniform3fv(progBlinn->getUniform("lightPos"), 1,
		glm::value_ptr(lightPosCam));
	glUniform3fv(progBlinn->getUniform("lightColor"), 1,
		glm::value_ptr(glm::vec3(1.0f, 1.0f, 1.0f)));
	glUniform3fv(progBlinn->getUniform("ka"), 1,
		glm::value_ptr(glm::vec3(0.2f, 0.2f, 0.2f)));
	glUniform3fv(progBlinn->getUniform("ks"), 1,
		glm::value_ptr(glm::vec3(0.5f, 0.5f, 0.5f)));
	glUniform1f(progBlinn->getUniform("s"), 50.0f);

	drawScene(MV, progBlinn, t);

	progBlinn->unbind();

	

	// Draw textured ground in MAIN viewport
	progGround->bind();
	glUniformMatrix4fv(progGround->getUniform("P"), 1, GL_FALSE,
		glm::value_ptr(P->topMatrix()));
	MV->pushMatrix();
	glUniformMatrix4fv(progGround->getUniform("MV"), 1, GL_FALSE,
		glm::value_ptr(MV->topMatrix()));
	glm::mat4 groundMVit = glm::transpose(glm::inverse(MV->topMatrix()));
	glUniformMatrix4fv(progGround->getUniform("MVit"), 1, GL_FALSE,
		glm::value_ptr(groundMVit));
	glUniform3fv(progGround->getUniform("lightPos"), 1,
		glm::value_ptr(lightPosCam));
	glUniform3fv(progGround->getUniform("lightColor"), 1,
		glm::value_ptr(glm::vec3(1.0f, 1.0f, 1.0f)));
	glUniform3fv(progGround->getUniform("ka"), 1,
		glm::value_ptr(glm::vec3(0.1f, 0.1f, 0.1f)));
	glUniform3fv(progGround->getUniform("ks"), 1,
		glm::value_ptr(glm::vec3(0.1f, 0.1f, 0.1f)));
	glUniform1f(progGround->getUniform("s"), 10.0f);
	groundTexture->bind(progGround->getUniform("texture0"));

	int gnd_pos = progGround->getAttribute("aPos");
	glEnableVertexAttribArray(gnd_pos);
	glBindBuffer(GL_ARRAY_BUFFER, groundPosID);
	glVertexAttribPointer(gnd_pos, 3, GL_FLOAT, GL_FALSE, 0, 0);

	int gnd_nor = progGround->getAttribute("aNor");
	glEnableVertexAttribArray(gnd_nor);
	glBindBuffer(GL_ARRAY_BUFFER, groundNorID);
	glVertexAttribPointer(gnd_nor, 3, GL_FLOAT, GL_FALSE, 0, 0);

	int gnd_tex = progGround->getAttribute("aTex");
	glEnableVertexAttribArray(gnd_tex);
	glBindBuffer(GL_ARRAY_BUFFER, groundTexID);
	glVertexAttribPointer(gnd_tex, 2, GL_FLOAT, GL_FALSE, 0, 0);

	glDrawArrays(GL_TRIANGLES, 0, 6);

	glDisableVertexAttribArray(gnd_tex);
	glDisableVertexAttribArray(gnd_nor);
	glDisableVertexAttribArray(gnd_pos);
	glBindBuffer(GL_ARRAY_BUFFER, 0);
	groundTexture->unbind();
	MV->popMatrix();
	progGround->unbind();

	MV->popMatrix();
	P->popMatrix();
	// TOP DOWN VIEWPORT
	if (topDownActive) {
		double s = 0.5;
		glViewport(0, 0, (int)(s * width), (int)(s * height));
		glEnable(GL_SCISSOR_TEST);
		glScissor(0, 0, (int)(s * width), (int)(s * height));
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glDisable(GL_SCISSOR_TEST);

		P->pushMatrix();
		P->loadIdentity();
		float halfW = 40.0f;
		float halfH = halfW / aspect;
		P->multMatrix(glm::ortho(-halfW, halfW, -halfH, halfH, 0.1f, 1000.0f));

		MV->pushMatrix();
		MV->loadIdentity();
		MV->multMatrix(glm::lookAt(
			glm::vec3(0.0f, 50.0f, 0.0f),
			glm::vec3(0.0f, 0.0f, 0.0f),
			glm::vec3(0.0f, 0.0f, -1.0f)
		));

		progBlinn->bind();
		glUniformMatrix4fv(progBlinn->getUniform("P"), 1, GL_FALSE, glm::value_ptr(P->topMatrix()));

		// Draw everything else first
		drawScene(MV, progBlinn, t);

		//DRAW THE CAMERA FRUSTUM
		MV->pushMatrix();
		// This puts the frustum model at the camera's location/rotation
		// We use inverse because ViewMatrix is World->Cam, and we need Cam->World
		glm::mat4 cameraMatrix = glm::inverse(camera->getViewMatrix());
		MV->multMatrix(cameraMatrix);

		// Scale it to match your Field of View
		float theta = camera->getFovy();
		float sX = aspect * tan(theta / 2.0f);
		float sY = tan(theta / 2.0f);
		MV->scale(sX, sY, 1.0f);

		glUniformMatrix4fv(progBlinn->getUniform("MV"), 1, GL_FALSE, glm::value_ptr(MV->topMatrix()));

		// Use a simple white color for the frustum "icon"
		glUniform3fv(progBlinn->getUniform("kd"), 1, glm::value_ptr(glm::vec3(1, 1, 1)));
		frustumShape->draw(progBlinn);
		MV->popMatrix();

		progBlinn->unbind();
		MV->popMatrix();
		P->popMatrix();

		glViewport(0, 0, width, height); // Reset for HUD
	}

	// ---- HUD ----
	glClear(GL_DEPTH_BUFFER_BIT);

	P->pushMatrix();
	P->loadIdentity();
	P->multMatrix(glm::ortho(-aspect, aspect, -1.0f, 1.0f, -10.0f, 10.0f));

	MV->pushMatrix();
	MV->loadIdentity();

	progBlinn->bind();
	glUniformMatrix4fv(progBlinn->getUniform("P"), 1, GL_FALSE,
		glm::value_ptr(P->topMatrix()));
	glUniform3fv(progBlinn->getUniform("lightPos"), 1,
		glm::value_ptr(glm::vec3(0.0f, 1.0f, 2.0f)));
	glUniform3fv(progBlinn->getUniform("lightColor"), 1,
		glm::value_ptr(glm::vec3(1.0f, 1.0f, 1.0f)));
	glUniform3fv(progBlinn->getUniform("ka"), 1,
		glm::value_ptr(glm::vec3(0.2f, 0.2f, 0.2f)));
	glUniform3fv(progBlinn->getUniform("ks"), 1,
		glm::value_ptr(glm::vec3(0.5f, 0.5f, 0.5f)));
	glUniform1f(progBlinn->getUniform("s"), 50.0f);

	// Upper left bunny
	MV->pushMatrix();
	MV->translate(glm::vec3(-aspect + 0.25f, 0.7f, 0.0f));
	MV->rotate(t, glm::vec3(0.0f, 1.0f, 0.0f));
	MV->scale(0.2f, 0.2f, 0.2f);
	glUniformMatrix4fv(progBlinn->getUniform("MV"), 1, GL_FALSE,
		glm::value_ptr(MV->topMatrix()));
	glm::mat4 hudMVit = glm::transpose(glm::inverse(MV->topMatrix()));
	glUniformMatrix4fv(progBlinn->getUniform("MVit"), 1, GL_FALSE,
		glm::value_ptr(hudMVit));
	glUniform3fv(progBlinn->getUniform("kd"), 1,
		glm::value_ptr(glm::vec3(0.8f, 0.7f, 0.7f)));
	teapotShape->draw(progBlinn);
	MV->popMatrix();

	// Upper right bunny
	MV->pushMatrix();
	MV->translate(glm::vec3(aspect - 0.25f, 0.6f, 0.0f));
	MV->rotate(t, glm::vec3(0.0f, 1.0f, 0.0f));
	MV->scale(0.2f, 0.2f, 0.2f);
	glUniformMatrix4fv(progBlinn->getUniform("MV"), 1, GL_FALSE,
		glm::value_ptr(MV->topMatrix()));
	hudMVit = glm::transpose(glm::inverse(MV->topMatrix()));
	glUniformMatrix4fv(progBlinn->getUniform("MVit"), 1, GL_FALSE,
		glm::value_ptr(hudMVit));
	glUniform3fv(progBlinn->getUniform("kd"), 1,
		glm::value_ptr(glm::vec3(0.8f, 0.7f, 0.7f)));
	bunnyShape->draw(progBlinn);
	MV->popMatrix();

	progBlinn->unbind();
	MV->popMatrix();
	P->popMatrix();

	GLSL::checkError(GET_FILE_LINE);
}

int main(int argc, char** argv)
{
	if (argc < 2) {  // changed from < 3 to < 2
		cout << "Usage: A4 RESOURCE_DIR" << endl;
		return 0;
	}
	RESOURCE_DIR = argv[1] + string("/");

	// Optional argument
	if (argc >= 3) {
		OFFLINE = atoi(argv[2]) != 0;
	}

	// Set error callback.
	glfwSetErrorCallback(error_callback);
	// Initialize the library.
	if (!glfwInit()) {
		return -1;
	}
	// Create a windowed mode window and its OpenGL context.
	window = glfwCreateWindow(640, 480, "YOUR NAME", NULL, NULL);
	if (!window) {
		glfwTerminate();
		return -1;
	}
	// Make the window's context current.
	glfwMakeContextCurrent(window);
	// Initialize GLEW.
	glewExperimental = true;
	if (glewInit() != GLEW_OK) {
		cerr << "Failed to initialize GLEW" << endl;
		return -1;
	}
	glGetError(); // A bug in glewInit() causes an error that we can safely ignore.
	cout << "OpenGL version: " << glGetString(GL_VERSION) << endl;
	cout << "GLSL version: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << endl;
	GLSL::checkVersion();
	// Set vsync.
	glfwSwapInterval(1);
	// Set keyboard callback.
	glfwSetKeyCallback(window, key_callback);
	// Set char callback.
	glfwSetCharCallback(window, char_callback);
	// Set cursor position callback.
	glfwSetCursorPosCallback(window, cursor_position_callback);
	// Set mouse button callback.
	glfwSetMouseButtonCallback(window, mouse_button_callback);
	// Set the window resize call back.
	glfwSetFramebufferSizeCallback(window, resize_callback);
	// Initialize scene.
	init();
	// Loop until the user closes the window.
	while (!glfwWindowShouldClose(window)) {
		// Render scene.
		render();
		// Swap front and back buffers.
		glfwSwapBuffers(window);
		// Poll for and process events.
		glfwPollEvents();
	}
	// Quit program.
	glfwDestroyWindow(window);
	glfwTerminate();
	return 0;
}