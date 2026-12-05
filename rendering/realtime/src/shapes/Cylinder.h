#pragma once

#include "Shape.h"

class Cylinder : public CappedShape
{
public:
    void updateParams(int param1, int param2);

private:
    void setVertexData();
};
