#ifndef SIMULATION_H
#define SIMULATION_H

#include "RigidBody.h"
#include "utils/sceneparser.h"
#include "CollisionDetection.h"


void ode_per_body(RenderShapeData& p, double t_0, float h);
void compute_force_torque_per_body(RenderShapeData& p, float t);
void derive_ddt_per_body(RigidBody& rb);

std::vector<Contact> checkForCollisions(std::vector<RenderShapeData> &primitives);
void updateFromODE(RenderShapeData& p);
void stepSolver(std::vector<RenderShapeData>& primitives, float simT, int stepsPerSecond);

inline bool g_hitThisStep = false;

#endif // SIMULATION_H
