#include "mipmaps.h"

#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>

static glm::vec3 texel(const QImage &image, int x, int y) {
    //wrap
    x = (x % image.width()+image.width()) % image.width();
    y = (y % image.height()+image.height()) % image.height();
    QRgb pixel = reinterpret_cast<const QRgb *>(image.constScanLine(y))[x];

    return glm::vec3(qRed(pixel), qGreen(pixel), qBlue(pixel)) / 255.0f;
}

// triangle filter
static QImage downsample(const QImage &input, int width, int height) {

    const QImage source = input.convertToFormat(QImage::Format_RGB32);
    width = std::clamp(width, 1, source.width());
    height = std::clamp(height, 1, source.height());
    std::vector<glm::vec3> horizontal(width * source.height());
    float radiusX = static_cast<float>(source.width()) / width;
    float radiusY = static_cast<float>(source.height()) / height;

    for (int x = 0; x < width; ++x) {
        float center = (x + 0.5f) * radiusX - 0.5f;
        int first = std::max(0, static_cast<int>(std::ceil(center - radiusX)));
        int last = std::min(source.width() - 1, static_cast<int>(std::floor(center + radiusX)));
        for (int y = 0; y < source.height(); ++y) {
            glm::vec3 sum(0.0f);
            float weights = 0.0f;
            for (int i = first; i <= last; ++i) {
                float weight = 1.0f - std::abs(i - center) / radiusX;
                sum += weight * texel(source, i, y);
                weights += weight;
            }
            horizontal[y * width + x] = sum / weights;
        }
    }

    QImage result(width, height, QImage::Format_RGB32);
    for (int y = 0; y < height; ++y) {
        float center = (y + 0.5f) * radiusY - 0.5f;
        int first = std::max(0, static_cast<int>(std::ceil(center - radiusY)));
        int last = std::min(source.height() - 1, static_cast<int>(std::floor(center + radiusY)));
        auto *row = reinterpret_cast<QRgb *>(result.scanLine(y));
        for (int x = 0; x < width; ++x) {
            glm::vec3 sum(0.0f);
            float weights = 0.0f;
            for (int i = first; i <= last; ++i) {
                float weight = 1.0f - std::abs(i - center) / radiusY;
                sum += weight * horizontal[i * width + x];
                weights += weight;
            }
            glm::vec3 color = glm::clamp(sum / weights, 0.0f, 1.0f) * 255.0f;
            row[x] = qRgb(std::lround(color.r), std::lround(color.g), std::lround(color.b));
        }
    }

    return result;
}

std::vector<QImage> materialMipLevels(const QImage &image) {
    if (image.isNull()) {

        return {};
    }
    std::vector<QImage> levels{image.convertToFormat(QImage::Format_RGB32)};
    int w = image.width(), h = image.height();
    while (w > 1 || h > 1) {
        w = std::max(1, w / 2);
        h = std::max(1, h / 2);
        levels.push_back(downsample(levels.front(), w, h));
    }

    return levels;
}
