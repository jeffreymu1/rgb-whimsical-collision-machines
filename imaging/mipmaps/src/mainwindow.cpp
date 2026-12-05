#include "mainwindow.h"
#include "canvas2d.h"
#include <iostream>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QDir>
#include <QMessageBox>

/**
 * @brief Parses command line arguments
 */
void MainWindow::parseCLIAndLoadSettings(QStringList args) {
    std::string filterType = "";
    if (args.count() > 1) {
        filterType = args.at(1).toStdString();
    }

    FilterType ft = FILTER_NONE;
    if (filterType == "identity") {
        filterType_label->setText("Identity Filter");
        ft = FILTER_IDENTITY;
    }
    else if (filterType == "shiftLeft") {
        filterType_label->setText("Shift Left Filter");
        ft = FILTER_SHIFT_LEFT;
    }
    else if (filterType == "shiftRight") {
        filterType_label->setText("Shift Right Filter");
        ft = FILTER_SHIFT_RIGHT;
    }
    else {
        std::cout << "Unknown filter type: \"" << filterType << "\"" << std::endl;
    }

    settings.loadSettingsOrDefaults(ft);
}

/**
 * @brief Sets up SupportCanvas2D and loads in saved settings if it exists
 */
void MainWindow::setupCanvas2D() {
    m_canvas = new Canvas2D();
    m_canvas->loadBlackImage();
}

/**
 * @brief Sets up the GUI
 */
void MainWindow::setupUI() {
    // Create layouts
    QVBoxLayout *vLayout = new QVBoxLayout();
    QHBoxLayout *hLayout = new QHBoxLayout();
    vLayout->setAlignment(Qt::AlignTop);
    vLayout->addLayout(hLayout);
    this->setLayout(vLayout);

    // Fonts for text
    QFont header;
    header.setPointSize(24);
    header.setBold(true);
    QFont italics;
    italics.setPointSize(14);
    italics.setItalic(true);

    // Create Labels
    filterType_label = new QLabel();
    filterType_label->setText("No Filter Selected");
    filterType_label->setFont(header);
    imageName_label = new QLabel();
    imageName_label->setText("(No Image Selected)");
    imageName_label->setFont(italics);

    // Create Buttons
    filter_button = new QPushButton();
    filter_button->setText("Apply Filter");
    revert_button = new QPushButton();
    revert_button->setText("Revert to Original Image");
    upload_button = new QPushButton();
    upload_button->setText("Choose Image");
    mipmap_button = new QPushButton();
    mipmap_button->setText("Generate Mipmap");
    save_mipmap_button = new QPushButton();
    save_mipmap_button->setText("Save Mipmap Levels");

    int buttonWidth = revert_button->sizeHint().width();
    filter_button->setFixedWidth(buttonWidth);
    mipmap_button->setFixedWidth(buttonWidth);
    save_mipmap_button->setFixedWidth(buttonWidth);
    revert_button->setFixedWidth(buttonWidth);

    // Connect Buttons
    connectButtons();
    updateButtonStates();

    // Add all UI elements to layouts
    hLayout->addWidget(imageName_label, 0, Qt::AlignCenter);
    hLayout->addWidget(filterType_label, 0, Qt::AlignCenter);
    hLayout->addWidget(upload_button, 0, Qt::AlignCenter);
    vLayout->addWidget(m_canvas, 1, Qt::AlignCenter);
    vLayout->addWidget(filter_button, 0, Qt::AlignCenter);
    vLayout->addWidget(mipmap_button, 0, Qt::AlignCenter);
    vLayout->addWidget(save_mipmap_button, 0, Qt::AlignCenter);
    vLayout->addWidget(revert_button, 0, Qt::AlignCenter);
}

/**
 * @brief Connects all GUI elements that need connecting
 */
void MainWindow::connectButtons() {
    connect(filter_button, &QPushButton::clicked, this, &MainWindow::onFilterButtonClick);
    connect(revert_button, &QPushButton::clicked, this, &MainWindow::onRevertButtonClick);
    connect(upload_button, &QPushButton::clicked, this, &MainWindow::onUploadButtonClick);
    connect(mipmap_button, &QPushButton::clicked, this, &MainWindow::onMipmapButtonClick);
    connect(save_mipmap_button, &QPushButton::clicked, this, &MainWindow::onSaveMipmapButtonClick);
}

void MainWindow::updateButtonStates() {
    bool hasImage = !m_imagePath.isEmpty();
    bool showingOriginalImage = hasImage && !m_mipmapGenerated;

    upload_button->setEnabled(true);
    filter_button->setEnabled(showingOriginalImage);
    mipmap_button->setEnabled(showingOriginalImage);
    save_mipmap_button->setEnabled(hasImage && m_mipmapGenerated);
    revert_button->setEnabled(hasImage);
}

/**
 * @brief Called when the Filter button is clicked. Filters and displays
 * the filtered image.
 */
void MainWindow::onFilterButtonClick() {
    if (m_imagePath.isEmpty() || m_mipmapGenerated) {
        return;
    }

    m_canvas->applyFilter();
    m_canvas->displayImage();
}

/**
 * @brief Called when the Revert button is clicked. Reverts and displays
 * the original image.
 */
void MainWindow::onRevertButtonClick() {
    if (m_imagePath.isEmpty()) {
        m_canvas->loadBlackImage();
        updateButtonStates();
        return;
    }

    if (m_canvas->loadImageFromFile(m_imagePath)) {
        m_mipmapGenerated = false;
    }
    updateButtonStates();
}

/**
 * @brief Called when the Upload Image button is clicked. Opens
 * a QFileDialog that allows user to select an image to upload.
 */
void MainWindow::onUploadButtonClick() {
    // Get new image path selected by user
    QString file = QFileDialog::getOpenFileName(this, tr("Open Image"), QDir::homePath(), tr("Image Files (*.png *.jpg *.jpeg)"));
    if (file.isEmpty()) { return; }

    if (!m_canvas->loadImageFromFile(file)) {
        updateButtonStates();
        return;
    }

    m_imagePath = file;
    m_mipmapGenerated = false;

    // Update image name QLabel
    QFileInfo fileInfo(m_imagePath);
    imageName_label->setText(fileInfo.fileName());

    // Save settings
    settings.lastSelectedImage = m_imagePath;
    settings.saveSettings();
    updateButtonStates();
}

/**
 * @brief Called when the Generate Mipmap button is clicked. Generates
 * and displays the mipmap chain visualization.
 */
void MainWindow::onMipmapButtonClick() {
    if (m_imagePath.isEmpty() || m_mipmapGenerated) {
        return;
    }

    if (m_canvas->filterMipmap()) {
        m_mipmapGenerated = true;
        updateButtonStates();
    }
}

/**
 * @brief Called when the Save Mipmap Levels button is clicked. Saves
 * each mipmap level as a separate image file in a folder.
 */
void MainWindow::onSaveMipmapButtonClick() {
    if (m_imagePath.isEmpty() || !m_mipmapGenerated) {
        return;
    }

    // First generate the mipmap chain
    m_canvas->saveMipmapLevels(m_imagePath);
}
