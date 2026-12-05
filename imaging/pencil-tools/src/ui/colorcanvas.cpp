#include "colorcanvas.h"
#include "RGBA.h"

void ColorCanvas::initializeColorCanvas() {

    // Task 6: initialize a 10 x 10 colorful canvas where each pixel has an
    //         RGBA value of (0, 123, 123, 255)
    m_canvasData.assign(100, RGBA(0,123,123));
    // Task 8: call the drawFlower() function to display the canvas with
    //         a couple of flowers

    // Task 7: uncomment this function
    // testPosToIndex();

    drawFlower(0,0);
    drawFlower(9,9);
    drawFlower(5,5);
}

void ColorCanvas::testPosToIndex() {
    // posToIndex() visual tester
    m_canvasData.at(posToIndex(0,0)) = RGBA{255, 0, 0};
    m_canvasData.at(posToIndex(0,5)) = RGBA{0, 255, 0};
    m_canvasData.at(posToIndex(3,5)) = RGBA{0, 0, 255};
}

int ColorCanvas::posToIndex(int x, int y) {
    // Task 7: debug this function so that it converts an (x, y) position
    //         into an index you can use to index into the array of canvas data.

    int index = y * 10 + x;
    return index;
}

void ColorCanvas::drawFlower(int x, int y) {
    // Task 8: draw flowers on your canvas. The inputs of this function are
    //         the x and y coordinates of the center of the flower
    auto put = [&](int x, int y, auto color) {
        if (x>=0 && x<10 && y>=0 && y<10) {m_canvasData[posToIndex(x,y)] = color;}
    };

    put(x,y,RGBA(255,255,255));
    put(x-1,y,RGBA(0,100,0));
    put(x,y-1,RGBA(0,100,0));
    put(x+1,y,RGBA(0,100,0));
    put(x,y+1,RGBA(0,100,0));
}

void ColorCanvas::mouseDown(int x, int y) {
    // Task 10: update the variable that keeps track of whether the LMB is being
    //          held down, then color the pixel corresponding to the input (x, y)
    //          coordinate, if within canvas bounds
    m_isDown = true;
    if (m_isDown && x>=0 && x<10 && y>=0 && y<10) {m_canvasData[posToIndex(x,y)] = m_pencilColor;}
}

void ColorCanvas::mouseMove(int x, int y) {
    // Task 9: color the pixel corresponding to the input (x, y) coordinate, if
    //         within canvas bounds
    if (m_isDown && x>=0 && x<10 && y>=0 && y<10) {m_canvasData[posToIndex(x,y)] = m_pencilColor;}

    // Task 10: update this function from the previous task so that the coloring
    //          of the canvas only happens if the LMB is being held down
}

void ColorCanvas::mouseUp(int x, int y) {
    // Task 10: update the variable that keeps track of whether the LMB is being
    //          held down
    m_isDown = false;
}
