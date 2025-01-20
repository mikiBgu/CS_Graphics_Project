// CubeMixer.h
#pragma once
#include "RubikCube.h"
#include <GLFW/glfw3.h>
#include <vector>
#include <string>
#include <cstdlib>
#include <ctime>
#include <iostream>

class CubeMixer
{
public:
    static void MixCube(RubikCube &cube, int numMoves, GLFWwindow *window, Shader &shader, glm::mat4 proj, glm::mat4 view);
};
