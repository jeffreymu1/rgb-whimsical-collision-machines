#include "canvas2d.h"
#include "RGBA.h"
#include <QString>
#include <QPainter>
#include <QImage>
#include <QDir>
#include <QFileInfo>
#include <QMessageBox>
#include <vector>

std::vector<RGBA> horizontalBoxPass(const std::vector<RGBA>& input, int width, int height) {
    const float SCALE = 1.f / 2.f;
    int newWidth = width * SCALE;
    std::vector<RGBA> output(newWidth * height);

    // Task 11a: Implement horizontal pass of the box filter
    // Apply the kernel horizontally, downsampling width by 2
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < newWidth; ++x) {
            RGBA a = input[y * width + 2 * x];
            RGBA b = input[y * width + 2 * x + 1];

            output[y * newWidth + x] = RGBA{
                static_cast<std::uint8_t>((a.r + b.r) / 2),
                static_cast<std::uint8_t>((a.g + b.g) / 2),
                static_cast<std::uint8_t>((a.b + b.b) / 2),
                static_cast<std::uint8_t>((a.a + b.a) / 2)
            };
        }
    }

    return output;
}

std::vector<RGBA> verticalBoxPass(const std::vector<RGBA>& input, int width, int height) {
    const float SCALE = 1.f / 2.f;
    int newHeight = height * SCALE;
    std::vector<RGBA> output(width * newHeight);

    // Task 11b: Implement vertical pass of the box filter
    // Apply the kernel vertically, downsampling height by 2
    for (int y = 0; y < newHeight; ++y) {
        for (int x = 0; x < width; ++x) {
            RGBA a = input[(2 * y) * width + x];
            RGBA b = input[(2 * y + 1) * width + x];

            output[y * width + x] = RGBA{
                static_cast<std::uint8_t>((a.r + b.r) / 2),
                static_cast<std::uint8_t>((a.g + b.g) / 2),
                static_cast<std::uint8_t>((a.b + b.b) / 2),
                static_cast<std::uint8_t>((a.a + b.a) / 2)
            };
        }
    }

    return output;
}

std::vector<RGBA> downsampleBy2(const std::vector<RGBA>& input, int width, int height) {
    const float SCALE = 1.f / 2.f;
    int newWidth = width * SCALE;
    int newHeight = height * SCALE;
    std::vector<RGBA> output(newWidth * newHeight);

    // Task 11: Implement downsampling by 2 using a separable box filter
    // The output image should be half the width and half the height of the input image
    // Steps:
    // 1. Call horizontalBoxPass to downsample width by 2
    // 2. Call verticalBoxPass on the intermediate result from Step 1 to downsample height by 2
    std::vector<RGBA> horizontal =
        horizontalBoxPass(input, width, height);

    return verticalBoxPass(horizontal, newWidth, height);
}

std::vector<std::vector<RGBA>> generateMipmapChain(const std::vector<RGBA>& original, 
                                                    int width, int height) {
    // Task 12: Generate a complete mipmap chain
    // Create multiple mipmap levels by repeatedly calling downsampleBy2
    // Each level should be half the dimensions of the previous level
    // Continue until width or height reaches 1
    std::vector<std::vector<RGBA>> mipmapChain;
    mipmapChain.push_back(original);

    while (width > 1 && height > 1) {
        std::vector<RGBA> next = downsampleBy2(mipmapChain.back(), width, height);
        mipmapChain.push_back(next);
        width /= 2;
        height /= 2;
    }

    return mipmapChain;
}

// -------------- YOU DO NOT NEED TO EDIT THE CODE BELOW -------------- //
QImage visualizeMipmapChain(const std::vector<std::vector<RGBA>>& mipmapChain,
                            int originalWidth, int originalHeight) {
    if (mipmapChain.empty()) {
        return QImage();
    }
    
    // Calculate total width needed for horizontal layout
    int padding = 10; // Small padding between levels
    int totalWidth = padding;
    int currentW = originalWidth;
    
    // Calculate total width by summing all mipmap widths
    for (size_t i = 0; i < mipmapChain.size(); i++) {
        totalWidth += currentW + padding;
        currentW /= 2;
        if (currentW < 1) break;
    }
    
    // Canvas height is just the original height
    int canvasWidth = totalWidth;
    int canvasHeight = originalHeight;
    
    // Create the output image with white background
    QImage visualization(canvasWidth, canvasHeight, QImage::Format_RGBA8888);
    visualization.fill(Qt::white);
    
    QPainter painter(&visualization);
    painter.setRenderHint(QPainter::Antialiasing);
    
    // Draw each mipmap level horizontally, all aligned to the top
    int xOffset = padding;
    int currentWidth = originalWidth;
    int currentHeight = originalHeight;
    
    for (size_t level = 0; level < mipmapChain.size(); level++) {
        const std::vector<RGBA>& mipData = mipmapChain[level];
        
        if (!mipData.empty()) {
            // Create QImage from RGBA data
            QImage mipImage(currentWidth, currentHeight, QImage::Format_RGBA8888);
            
            for (int y = 0; y < currentHeight; y++) {
                for (int x = 0; x < currentWidth; x++) {
                    int idx = y * currentWidth + x;
                    const RGBA& pixel = mipData[idx];
                    mipImage.setPixelColor(x, y, QColor(pixel.r, pixel.g, pixel.b, pixel.a));
                }
            }
            
            // Draw the mipmap image aligned to top (y = 0)
            painter.drawImage(QPoint(xOffset, 0), mipImage);
            
            // Update x position for next level
            xOffset += currentWidth + padding;
        }
        
        // Update dimensions for next level
        currentWidth /= 2;
        currentHeight /= 2;
        
        // Stop if we've reached very small sizes
        if (currentWidth < 1 || currentHeight < 1) {
            break;
        }
    }
    
    return visualization;
}

bool Canvas2D::filterMipmap() {
    if (m_data.empty() || m_canvasW <= 0 || m_canvasH <= 0) {
        return false;
    }

    // Generate mipmap chain
    std::vector<std::vector<RGBA>> mipmapChain = generateMipmapChain(m_data, m_canvasW, m_canvasH);
    
    // Create visualization
    QImage result = visualizeMipmapChain(mipmapChain, m_canvasW, m_canvasH);
    if (result.isNull()) {
        return false;
    }
    
    // Update canvas with the visualization
    result = result.convertToFormat(QImage::Format_RGBA8888);
    
    // Update dimensions
    m_canvasW = result.width();
    m_canvasH = result.height();
    m_displayW = m_canvasW;
    m_displayH = m_canvasH;
    
    // Directly copy pixel data from QImage to m_data
    const uchar* pixels = result.bits();
    m_data.assign(reinterpret_cast<const RGBA*>(pixels), 
                  reinterpret_cast<const RGBA*>(pixels + result.sizeInBytes()));
    
    // Display the result
    displayImage();
    return true;
}

void Canvas2D::saveMipmapLevels(const QString &originalImagePath) {
    // First, reload the original image to get the actual image data (not the visualization)
    QImage originalImage;
    if (!originalImage.load(originalImagePath)) {
        QMessageBox::warning(nullptr, "Error", "Failed to load original image");
        return;
    }
    
    // Convert original image to RGBA format
    originalImage = originalImage.convertToFormat(QImage::Format_RGBA8888);
    int origWidth = originalImage.width();
    int origHeight = originalImage.height();
    
    // Convert QImage to RGBA vector
    std::vector<RGBA> originalData;
    originalData.reserve(origWidth * origHeight);
    for (int y = 0; y < origHeight; y++) {
        for (int x = 0; x < origWidth; x++) {
            QColor color = originalImage.pixelColor(x, y);
            originalData.push_back(RGBA{
                static_cast<std::uint8_t>(color.red()),
                static_cast<std::uint8_t>(color.green()),
                static_cast<std::uint8_t>(color.blue()),
                static_cast<std::uint8_t>(color.alpha())
            });
        }
    }
    
    // Generate mipmap chain from the original image data
    std::vector<std::vector<RGBA>> mipmapChain = generateMipmapChain(originalData, origWidth, origHeight);
    
    if (mipmapChain.empty()) {
        return;
    }
    
    // Create folder name based on original image name
    QFileInfo fileInfo(originalImagePath);
    QString baseName = fileInfo.baseName();
    if (baseName.isEmpty()) {
        baseName = "image";
    }
    
    // Save alongside the ground-truth mipmaps, rather than under resources.
    QString folderPath = QDir::cleanPath(
        fileInfo.dir().absoluteFilePath("../mipmaps_generated/student_generations/mipmap_" + baseName));
    QDir dir;
    if (!dir.mkpath(folderPath)) {
        QMessageBox::warning(nullptr, "Error", "Failed to create folder for mipmap levels");
        return;
    }
    
    // Save each mipmap level
    int currentWidth = origWidth;
    int currentHeight = origHeight;
    
    for (size_t level = 0; level < mipmapChain.size(); level++) {
        const std::vector<RGBA>& mipData = mipmapChain[level];
        
        if (!mipData.empty()) {
            // Create QImage from RGBA data
            QImage mipImage(currentWidth, currentHeight, QImage::Format_RGBA8888);
            
            for (int y = 0; y < currentHeight; y++) {
                for (int x = 0; x < currentWidth; x++) {
                    int idx = y * currentWidth + x;
                    const RGBA& pixel = mipData[idx];
                    mipImage.setPixelColor(x, y, QColor(pixel.r, pixel.g, pixel.b, pixel.a));
                }
            }
            
            // Save the image
            QString filename = QString("%1/mip_level_%2_%3x%4.png")
                .arg(folderPath)
                .arg(level)
                .arg(currentWidth)
                .arg(currentHeight);
            
            if (!mipImage.save(filename)) {
                QMessageBox::warning(nullptr, "Error", QString("Failed to save mipmap level %1").arg(level));
            }
        }
        
        // Update dimensions for next level
        currentWidth /= 2;
        currentHeight /= 2;
        
        if (currentWidth < 1 || currentHeight < 1) {
            break;
        }
    }
    
    QMessageBox::information(nullptr, "Success", 
        QString("Mipmap levels saved to:\n%1").arg(folderPath));
}
