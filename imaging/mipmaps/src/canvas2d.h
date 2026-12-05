#pragma once

#include <QLabel>
#include "RGBA.h"
#include "settings.h"

enum ShiftDirection {
    SHIFT_LEFT,
    SHIFT_RIGHT
};

class Canvas2D : public QLabel {
    Q_OBJECT
public:
    bool loadImageFromFile(const QString &file);
    void loadBlackImage();
    void displayImage();

    int getWidth() { return m_canvasW; }
    int getHeight() { return m_canvasH; }
    std::vector<RGBA> &getImage() { return m_data; }

    // TODO: Implement the functions below
    void applyFilter();
    void filterIdentity();
    void filterShift(ShiftDirection shiftDir);
    
    bool filterMipmap();
    void saveMipmapLevels(const QString &originalImagePath);

protected:
    std::vector<RGBA> m_data; // Image data; used in filter implementations
    int m_canvasW; // Canvas width
    int m_canvasH; // Canvas height
    int m_displayW; // On-screen canvas width
    int m_displayH; // On-screen canvas height
};
