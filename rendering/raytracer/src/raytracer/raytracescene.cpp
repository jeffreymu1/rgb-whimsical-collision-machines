#include <stdexcept>
#include "raytracescene.h"
#include "utils/sceneparser.h"
#include <algorithm>
#include <cmath>
#include "utils/mippalette.h"

glm::vec3 texel(const QImage &image, int x, int y) {
    //wrap
    x = (x % image.width()+image.width()) % image.width();
    y = (y % image.height()+image.height()) % image.height();
    QRgb pixel = reinterpret_cast<const QRgb *>(image.constScanLine(y))[x];

    return glm::vec3(qRed(pixel), qGreen(pixel), qBlue(pixel)) / 255.0f;
}

glm::vec3 bilinear(const QImage &image, glm::vec2 uv) {
    float x = uv.x * image.width() - 0.5f;
    float y = (1.0f - uv.y) * image.height() - 0.5f;

    int x0 = static_cast<int>(std::floor(x));
    int y0 = static_cast<int>(std::floor(y));

    float sx = x - x0;
    float sy = y - y0;

    glm::vec3 top = (1.0f - sx) * texel(image, x0, y0) + sx * texel(image, x0 + 1, y0);
    glm::vec3 bottom = (1.0f - sx) * texel(image, x0, y0 + 1) + sx * texel(image, x0 + 1, y0 + 1);
    
    return (1.0f - sy) * top + sy * bottom;
}

// triangle filter
QImage Texture::downsample(const QImage &input, int width, int height) {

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
        for (int x =0; x < width; ++x) {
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


// constructor implementation
Texture::Texture(const std::string &filename, bool mipmapping) {
    m_levels.push_back(QImage(QString::fromStdString(filename)).convertToFormat(QImage::Format_RGB32));
    if (isNull() || !mipmapping) return;
    int w = width();
    int h = height();

    //continue until both dims reach 1
    while (w > 1 || h > 1) {
        w = std::max(1, w / 2);
        h = std::max(1, h / 2);
        m_levels.push_back(downsample(m_levels.front(), w, h));
    }
}


glm::vec3 Texture::sample(glm::vec2 uv, TextureFilterType filter, float level, bool debugColors) const {
    uv -= glm::floor(uv);
    level = std::clamp(level, 0.0f, static_cast<float>(m_levels.size() - 1));

    if (debugColors) {
        auto colorAtLevel = [](int mip) {
            const QColor &color = mipPalette[std::min(mip, static_cast<int>(mipPalette.size()) - 1)];
            return glm::vec3(color.red(),color.green(),color.blue()) / 255.0f;
        };

        if (filter != TextureFilterType::Trilinear) return colorAtLevel(static_cast<int>(std::ceil(level)));

        int low = static_cast<int>(std::floor(level));
        int high = std::min(low+1, static_cast<int>(m_levels.size()) - 1);
        float weight = level-low;

        return (1.0f - weight) * colorAtLevel(low) + weight * colorAtLevel(high);
    }
    
    if (filter == TextureFilterType::Nearest) {
        const QImage &image = m_levels[static_cast<int>(std::ceil(level))];
        int x = static_cast<int>(uv.x * image.width());
        int y = std::min(static_cast<int>((1.0f - uv.y) * image.height()), image.height() - 1);
        
        return texel(image,x,y);
    }

    if (filter == TextureFilterType::Bilinear)
        return bilinear(m_levels[static_cast<int>(std::ceil(level))], uv);

    int low = static_cast<int>(std::floor(level));
    int high = std::min(low + 1, static_cast<int>(m_levels.size() - 1));
    float weight = level - low;


    return (1.0f - weight) *bilinear(m_levels[low],uv) + weight * bilinear(m_levels[high],uv);
}



RayTraceScene::RayTraceScene(int width, int height, const RenderData &metaData, bool loadTextures, bool mipmapping):
    m_width(width), m_height(height), m_globalData(metaData.globalData), m_camera(metaData.cameraData, width, height), m_shapes(metaData.shapes), m_lights(metaData.lights)
{

    for (RenderShapeData &shape : m_shapes) {
        shape.ictm = glm::inverse(shape.ctm);
        shape.normalM = glm::transpose(glm::mat3(shape.ictm));

        // use curr shape tex info
        const SceneFileMap &map = shape.primitive.material.textureMap;
        if (loadTextures && map.isUsed) m_textures.try_emplace(map.filename, map.filename, mipmapping);
    }
    m_bvh.build(m_shapes);
}


// look up function by scene
const Texture *RayTraceScene::getTexture(const std::string &filename) const {
    auto entry = m_textures.find(filename);
    
    return entry == m_textures.end() ? nullptr : &entry->second;
}

const int& RayTraceScene::width() const {
    // Optional TODO: implement the getter or make your own design
    return m_width;
}

const int& RayTraceScene::height() const {
    // Optional TODO: implement the getter or make your own design
    return m_height;
}

const SceneGlobalData& RayTraceScene::getGlobalData() const {
    // Optional TODO: implement the getter or make your own design
    return m_globalData;
}

const Camera& RayTraceScene::getCamera() const {
    // Optional TODO: implement the getter or make your own design
    return m_camera;
}

const std::vector<RenderShapeData> &RayTraceScene::getShapes() const {
    return m_shapes;
}

const std::vector<SceneLightData> &RayTraceScene::getLights() const {
    return m_lights;
}

const BVH &RayTraceScene::getBVH() const {
    return m_bvh;
}
