#include "canvas2d.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QPainter>
#include <iostream>
#include "settings.h"
#include <QRandomGenerator>

/**
 * @brief Initializes new 500x500 canvas
 */
void Canvas2D::init() {
    setMouseTracking(true);
    m_width = 1000;
    m_height = 1000;
    m_isDown = false;
    clearCanvas();
}

/**
 * @brief Canvas2D::clearCanvas sets all canvas pixels to blank white
 */
void Canvas2D::clearCanvas() {
    m_data.assign(m_width * m_height, RGBA{255, 255, 255, 255});
    settings.imagePath = "";
    displayImage();
}

/**
 * @brief Stores the image specified from the input file in this class's
 * `std::vector<RGBA> m_image`.
 * Also saves the image width and height to canvas width and height
 * respectively.
 * @param file: file path to an image
 * @return True if successfully loads image, False otherwise.
 */
bool Canvas2D::loadImageFromFile(const QString& file) {
    QImage myImage;
    if (!myImage.load(file)) {
        std::cout << "Failed to load in image" << std::endl;
        return false;
    }
    myImage = myImage.convertToFormat(QImage::Format_RGBX8888);
    m_width = myImage.width();
    m_height = myImage.height();
    QByteArray arr = QByteArray::fromRawData((const char*)myImage.bits(),
                                             myImage.sizeInBytes());

    m_data.clear();
    m_data.reserve(m_width * m_height);
    for (int i = 0; i < arr.size() / 4; i++) {
        m_data.push_back(
            RGBA{(std::uint8_t)arr[4 * i], (std::uint8_t)arr[4 * i + 1],
                 (std::uint8_t)arr[4 * i + 2], (std::uint8_t)arr[4 * i + 3]});
    }
    displayImage();
    return true;
}

/**
 * @brief Saves the current canvas image to the specified file path.
 * @param file: file path to save image to
 * @return True if successfully saves image, False otherwise.
 */
bool Canvas2D::saveImageToFile(const QString& file) {
    QImage myImage = QImage(m_width, m_height, QImage::Format_RGBX8888);
    for (int i = 0; i < m_data.size(); i++) {
        myImage.setPixelColor(
            i % m_width, i / m_width,
            QColor(m_data[i].r, m_data[i].g, m_data[i].b, m_data[i].a));
    }
    if (!myImage.save(file)) {
        std::cout << "Failed to save image" << std::endl;
        return false;
    }
    return true;
}

/**
 * @brief Get Canvas2D's image data and display this to the GUI
 */
void Canvas2D::displayImage() {
    QByteArray img(reinterpret_cast<const char*>(m_data.data()),
                   4 * m_data.size());
    QImage now = QImage((const uchar*)img.data(), m_width, m_height,
                        QImage::Format_RGBX8888);
    setPixmap(QPixmap::fromImage(now));
    setFixedSize(m_width, m_height);
    update();
}

/**
 * @brief Canvas2D::resize resizes canvas to new width and height
 * @param w
 * @param h
 */
void Canvas2D::resize(int w, int h) {
    m_width = w;
    m_height = h;
    m_data.resize(w * h);
    displayImage();
}

/**
 * @brief Called when any of the parameters in the UI are modified.
 */
void Canvas2D::settingsChanged() {
    // this saves your UI settings locally to load next time you run the program
    settings.saveSettings();

    // TODO: fill in what you need to do when brush or filter parameters change
    rebuildBrush();
}

int Canvas2D::posToIndex(int x, int y) {
    return y * m_width + x;
}

auto Canvas2D::sameColor(const RGBA &a, const RGBA &b) {
    return a.r == b.r && a.b == b.b && a.g == b.g;
}

void Canvas2D::rebuildBrush() {
    int radius = settings.brushRadius;
    m_maskSide = 2 * radius + 1;

    m_brushMask.assign(m_maskSide * m_maskSide, 0.0f);
    m_colorMask.assign(m_maskSide * m_maskSide, RGBA{0,0,0,0});

    for (int maskY = 0; maskY < m_maskSide; ++maskY) {
        for (int maskX = 0; maskX < m_maskSide; ++maskX) {
            int dx = maskX - radius;
            int dy = maskY - radius;
            float weight = maskVal(dx, dy, radius, settings.brushType);
            m_brushMask[maskY * m_maskSide + maskX] = weight;
        }
    }
}


float Canvas2D::maskVal(int mx, int my, int radius, int brushType) {
    float distance = std::sqrt(mx * mx + my * my);
    if (distance > radius or radius == 0) return 0;

    if (brushType == BRUSH_CONSTANT || brushType == BRUSH_SPRAY) return 1;
    if (brushType == BRUSH_LINEAR || brushType == BRUSH_SMUDGE) return 1-distance/radius;
    if (brushType == BRUSH_QUADRATIC) return (1-distance/radius)*(1-distance/radius);

    return 0;
}


void Canvas2D::paint(int x, int y) {
    if (m_brushMask.empty()) rebuildBrush();

    RGBA brushColor = settings.brushColor;
    int brushRadius = settings.brushRadius;
    int brushType = settings.brushType;
    float brushOpacity = brushColor.a / 255.0f;


    for (int maskY = 0; maskY < m_maskSide; ++maskY) {
        for (int maskX = 0; maskX < m_maskSide; ++maskX) {

            int canvasY = y + maskY - brushRadius;
            int canvasX = x + maskX - brushRadius;
            if (canvasX < 0 || canvasX >= m_width || canvasY < 0 || canvasY >= m_height) continue;

            int maskIndex = maskY * m_maskSide + maskX;
            float weight = m_brushMask[maskIndex];
            float strength = brushType == BRUSH_SMUDGE ? weight : weight * brushOpacity;
            if (strength <= 0.0f) continue;

            RGBA source = brushType == BRUSH_SMUDGE ? m_colorMask[maskIndex] : brushColor;
            if (source.a == 0 && brushType == BRUSH_SMUDGE) continue;

            int canvasIdx = posToIndex(canvasX, canvasY);
            RGBA &dest = m_data[canvasIdx];

            if (brushType == BRUSH_SMUDGE) dest = blendPix(dest, source, strength);

            // ec: spray
            else if (brushType == BRUSH_SPRAY) {
                int random = QRandomGenerator::global()->bounded(100); // 0-99
                //the following should be true brushDensity% of the time
                if (random < settings.brushDensity) dest = blendPix(dest, brushColor, brushOpacity);
            }

            else if (!settings.fixAlphaBlending) dest = blendPix(dest, source, strength);

            // alpha blending ec
            else if (strength > m_strokeStrength[canvasIdx]) {
                m_strokeStrength[canvasIdx] = strength;
                dest = blendPix(m_strokeStart[canvasIdx], source, strength);
            }
        }
    }
    if (settings.brushType == BRUSH_SMUDGE) pickupSmudge(x, y);
    displayImage();
}


void Canvas2D::pickupSmudge(int x, int y) {
    int brushRadius = settings.brushRadius;

    for (int maskY = 0; maskY < m_maskSide; ++maskY) {
        for (int maskX = 0; maskX < m_maskSide; ++maskX) {
            int canvasX = x + maskX - brushRadius;
            int canvasY = y + maskY - brushRadius;
            int maskIndex = maskY * m_maskSide + maskX;

            if (canvasX >= 0 && canvasX < m_width && canvasY >= 0 && canvasY < m_height) {
                m_colorMask[maskIndex] = m_data[posToIndex(canvasX, canvasY)];
            }
            else {m_colorMask[maskIndex] = RGBA{0,0,0,0};
            }
        }
    }
}


void Canvas2D::fill(int x, int y) {
    if (x < 0 || x >= m_width || y < 0 || y >= m_height) return;

    std::stack<int> pending; // store
    std::vector<bool> seen(m_data.size(), false); // prevent redundant checks

    RGBA source = settings.brushColor;
    float opacity = source.a / 255.0f;
    if (opacity == 0.0f) return;

    int startIndex = posToIndex(x, y);
    RGBA target = m_data[startIndex];

    pending.push(startIndex);
    seen[startIndex] = true;


    while (!pending.empty()) {
        int ele = pending.top();
        pending.pop();

        if (!sameColor(m_data[ele], target)) continue;

        m_data[ele] = blendPix(m_data[ele], source, opacity);

        int canvasY = ele / m_width;
        int canvasX = ele % m_width;

        auto pushNear = [&](int nx, int ny) {
            if (nx < 0 || nx >= m_width || ny < 0 || ny >= m_height) return;

            int nearIdx = posToIndex(nx, ny);
            if (!seen[nearIdx]) {
                seen[nearIdx] = true;
                pending.push(nearIdx);
            }
        };

        pushNear(canvasX - 1, canvasY);
        pushNear(canvasX + 1, canvasY);
        pushNear(canvasX, canvasY - 1);
        pushNear(canvasX, canvasY + 1);
    }

    displayImage();
}



RGBA Canvas2D::blendPix(const RGBA &dest, const RGBA &source, float strength) {
    return RGBA{
        static_cast<std::uint8_t>((1-strength) * dest.r + strength * source.r + 0.5f),
        static_cast<std::uint8_t>((1-strength) * dest.g + strength * source.g + 0.5f),
        static_cast<std::uint8_t>((1-strength) * dest.b + strength * source.b + 0.5f),
        255};
}



/**
 * @brief These functions are called when the mouse is clicked and dragged on
 * the canvas
 */
void Canvas2D::mouseDown(int x, int y) {
    m_isDown = true;

    if (m_brushMask.empty()) rebuildBrush();

    if (settings.brushType == BRUSH_SMUDGE) pickupSmudge(x, y);

    else if (settings.brushType == BRUSH_FILL) fill(x, y);

    else {
        m_strokeStart = m_data;
        m_strokeStrength.assign(m_data.size(), 0.0f);
        paint(x,y);
    }
}

void Canvas2D::mouseDragged(int x, int y) {
    if (m_isDown) paint(x,y);
}

void Canvas2D::mouseUp(int x, int y) {
    m_isDown = false;
}