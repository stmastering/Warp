#include "MainWindow.h"
#include "ImageCanvas.h"

#include <QComboBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>
#include <QWidget>
#include <QImageReader>
#include <QImageWriter>
#include <QFileInfo>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QToolButton>
#include <algorithm>

namespace {
QString regionName(WarpRegion region)
{
    switch (region) {
    case WarpRegion::Face: return "Face width";
    case WarpRegion::Shoulders: return "Shoulders";
    case WarpRegion::Waist: return "Waist";
    case WarpRegion::Hips: return "Hips";
    case WarpRegion::Manual: return "Manual";
    }
    return "Region";
}
}

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent)
{
    buildUi();
    applyDarkTheme();
    resize(1280, 820);
    setWindowTitle("AUTOPORTRAIT  /  WARP");
}

void MainWindow::buildUi()
{
    auto* root = new QWidget(this);
    auto* layout = new QHBoxLayout(root);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    auto* sidebar = new QFrame(root);
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(310);
    auto* side = new QVBoxLayout(sidebar);
    side->setContentsMargins(22, 24, 22, 22);
    side->setSpacing(16);

    auto* brand = new QLabel("AUTOPORTRAIT", sidebar);
    brand->setObjectName("brand");
    auto* product = new QLabel("W A R P   /   STUDIO", sidebar);
    product->setObjectName("muted");
    side->addWidget(brand);
    side->addWidget(product);

    auto* open = new QPushButton("＋   Open image", sidebar);
    open->setObjectName("primaryButton");
    connect(open, &QPushButton::clicked, this, &MainWindow::openImage);
    side->addWidget(open);

    auto* separator = new QFrame(sidebar);
    separator->setFrameShape(QFrame::HLine);
    separator->setObjectName("separator");
    side->addWidget(separator);

    auto* section = new QLabel("TRANSFORM", sidebar);
    section->setObjectName("sectionTitle");
    side->addWidget(section);

    m_region = new QComboBox(sidebar);
    m_region->addItem("Face width", static_cast<int>(WarpRegion::Face));
    m_region->addItem("Shoulders", static_cast<int>(WarpRegion::Shoulders));
    m_region->addItem("Waist", static_cast<int>(WarpRegion::Waist));
    m_region->addItem("Hips", static_cast<int>(WarpRegion::Hips));
    m_region->addItem("Manual push brush", static_cast<int>(WarpRegion::Manual));
    side->addWidget(new QLabel("Anatomical area", sidebar));
    side->addWidget(m_region);
    connect(m_region, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &MainWindow::selectRegion);

    auto* anchorHint = new QLabel("Click the center of a body area, then adjust Width. In Manual push brush mode, drag directly across the image.", sidebar);
    anchorHint->setObjectName("hint");
    anchorHint->setWordWrap(true);
    side->addWidget(anchorHint);

    auto* strengthHeader = new QHBoxLayout;
    strengthHeader->addWidget(new QLabel("Width", sidebar));
    strengthHeader->addStretch();
    m_strengthValue = new QLabel("0%", sidebar);
    m_strengthValue->setObjectName("valueLabel");
    strengthHeader->addWidget(m_strengthValue);
    side->addLayout(strengthHeader);

    m_strength = new QSlider(Qt::Horizontal, sidebar);
    m_strength->setRange(-65, 65);
    m_strength->setValue(0);
    m_strength->setToolTip("Negative narrows; positive widens");
    side->addWidget(m_strength);
    auto* strengthLegend = new QHBoxLayout;
    strengthLegend->addWidget(new QLabel("Narrow", sidebar));
    strengthLegend->addStretch();
    strengthLegend->addWidget(new QLabel("Widen", sidebar));
    side->addLayout(strengthLegend);

    auto* radiusHeader = new QHBoxLayout;
    radiusHeader->addWidget(new QLabel("Influence radius", sidebar));
    radiusHeader->addStretch();
    auto* radiusValue = new QLabel("220 px", sidebar);
    radiusValue->setObjectName("valueLabel");
    radiusHeader->addWidget(radiusValue);
    side->addLayout(radiusHeader);

    m_radius = new QSlider(Qt::Horizontal, sidebar);
    m_radius->setRange(40, 900);
    m_radius->setValue(220);
    side->addWidget(m_radius);
    connect(m_radius, &QSlider::valueChanged, this, [this, radiusValue](int value) {
        radiusValue->setText(QString::number(value) + " px");
        updatePreview();
    });
    connect(m_strength, &QSlider::valueChanged, this, [this](int value) {
        m_strengthValue->setText((value > 0 ? "+" : "") + QString::number(value) + "%");
        updatePreview();
    });

    auto* separator2 = new QFrame(sidebar);
    separator2->setFrameShape(QFrame::HLine);
    separator2->setObjectName("separator");
    side->addWidget(separator2);

    auto* modeTitle = new QLabel("WORKFLOW", sidebar);
    modeTitle->setObjectName("sectionTitle");
    side->addWidget(modeTitle);
    auto* modeHint = new QLabel("Non-destructive editing\nAll previews are rendered from the original image. Choose a region, place its anchor, then adjust Width.", sidebar);
    modeHint->setObjectName("hint");
    modeHint->setWordWrap(true);
    side->addWidget(modeHint);

    side->addStretch();

    auto* reset = new QPushButton("Reset all", sidebar);
    connect(reset, &QPushButton::clicked, this, &MainWindow::resetEdits);
    side->addWidget(reset);

    auto* export = new QPushButton("Export result", sidebar);
    export->setObjectName("primaryButton");
    connect(export, &QPushButton::clicked, this, &MainWindow::exportImage);
    side->addWidget(export);

    auto* workspace = new QWidget(root);
    auto* work = new QVBoxLayout(workspace);
    work->setContentsMargins(0, 0, 0, 0);
    work->setSpacing(0);

    auto* topbar = new QFrame(workspace);
    topbar->setObjectName("topbar");
    topbar->setFixedHeight(64);
    auto* top = new QHBoxLayout(topbar);
    top->setContentsMargins(24, 0, 24, 0);
    auto* title = new QLabel("Body & face reshape", topbar);
    title->setObjectName("pageTitle");
    top->addWidget(title);
    top->addStretch();
    m_status = new QLabel("No image loaded", topbar);
    m_status->setObjectName("muted");
    top->addWidget(m_status);
    work->addWidget(topbar);

    m_canvas = new ImageCanvas(workspace);
    work->addWidget(m_canvas, 1);
    connect(m_canvas, &ImageCanvas::anchorPlaced, this, &MainWindow::setAnchor);
    connect(m_canvas, &ImageCanvas::brushStroke, this, &MainWindow::addManualStroke);
    layout->addWidget(sidebar);
    layout->addWidget(workspace, 1);
    setCentralWidget(root);
    statusBar()->setVisible(false);
}

void MainWindow::applyDarkTheme()
{
    setStyleSheet(R"(
        QMainWindow, QWidget { background: #171a20; color: #e7eaf0; font-family: "Inter", "Segoe UI", sans-serif; font-size: 13px; }
        #sidebar { background: #1d2129; border-right: 1px solid #2a303a; }
        #brand { color: #f4f6fa; font-size: 19px; font-weight: 800; letter-spacing: 1px; }
        #muted, #hint { color: #8d97a6; }
        #hint { line-height: 1.4; }
        #sectionTitle { color: #6fd8c4; font-size: 10px; font-weight: 800; letter-spacing: 1.8px; }
        #pageTitle { font-size: 15px; font-weight: 650; }
        #topbar { background: #1d2129; border-bottom: 1px solid #2a303a; }
        #separator { color: #303743; }
        #valueLabel { color: #75ddc8; font-weight: 700; }
        QComboBox { background: #292f39; border: 1px solid #394250; border-radius: 7px; padding: 10px; min-height: 20px; }
        QComboBox QAbstractItemView { background: #252b34; selection-background-color: #276e65; }
        QPushButton { background: #2a303a; border: 1px solid #3a4350; border-radius: 8px; padding: 11px 12px; font-weight: 650; }
        QPushButton:hover { background: #343d49; }
        QPushButton#primaryButton { background: #287d70; border: 1px solid #329987; color: white; }
        QPushButton#primaryButton:hover { background: #329887; }
        QSlider::groove:horizontal { height: 5px; background: #39414d; border-radius: 2px; }
        QSlider::sub-page:horizontal { background: #55cbb5; border-radius: 2px; }
        QSlider::add-page:horizontal { background: #39414d; border-radius: 2px; }
        QSlider::handle:horizontal { background: #e8f4f1; width: 15px; margin: -6px 0; border-radius: 7px; }
    )");
}

void MainWindow::openImage()
{
    const QString path = QFileDialog::getOpenFileName(
        this, "Open image", QString(),
        "Images (*.png *.jpg *.jpeg *.tif *.tiff *.bmp *.webp)");
    if (path.isEmpty())
        return;

    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QImage loaded = reader.read();
    if (loaded.isNull()) {
        QMessageBox::warning(this, "Open image", reader.errorString());
        return;
    }

    m_source = loaded.convertToFormat(QImage::Format_ARGB32);
    m_operations.clear();
    m_anchor = {-1.0, -1.0};
    updatePreview();
    m_status->setText(QString("%1 × %2").arg(m_source.width()).arg(m_source.height()));
}

void MainWindow::exportImage()
{
    if (m_source.isNull())
        return;
    const QString path = QFileDialog::getSaveFileName(
        this, "Export image", "autoportrait-warp.png",
        "PNG image (*.png);;JPEG image (*.jpg *.jpeg);;TIFF image (*.tif *.tiff)");
    if (path.isEmpty())
        return;

    std::vector<WarpOperation> fullSize = m_operations;
    const double sx = static_cast<double>(m_source.width()) / m_preview.width();
    const double sy = static_cast<double>(m_source.height()) / m_preview.height();
    for (auto& op : fullSize) {
        op.center.setX(op.center.x() * sx);
        op.center.setY(op.center.y() * sy);
        op.radius *= (sx + sy) * 0.5;
    }
    const QImage result = WarpEngine::render(m_source, fullSize);
    QImageWriter writer(path);
    if (!writer.write(result)) {
        QMessageBox::warning(this, "Export image", writer.errorString());
        return;
    }
    m_status->setText("Exported  " + QFileInfo(path).fileName());
}

void MainWindow::updatePreview()
{
    if (m_source.isNull())
        return;

    constexpr int maxPreviewSide = 1800;
    m_preview = m_source;
    if (std::max(m_source.width(), m_source.height()) > maxPreviewSide)
        m_preview = m_source.scaled(maxPreviewSide, maxPreviewSide,
                                    Qt::KeepAspectRatio, Qt::SmoothTransformation);
    if (m_anchor.x() < 0.0 || m_anchor.y() < 0.0)
        m_anchor = suggestedAnchor(m_activeRegion);

    if (m_activeRegion != WarpRegion::Manual) {
        auto op = currentOperation();
        auto it = std::find_if(m_operations.begin(), m_operations.end(),
            [this](const WarpOperation& item) { return item.region == m_activeRegion; });
        if (it == m_operations.end())
            m_operations.push_back(op);
        else
            *it = op;
    }

    m_canvas->setImage(WarpEngine::render(m_preview, m_operations));
    m_canvas->setActiveAnchor(m_anchor);
}

WarpOperation MainWindow::currentOperation() const
{
    WarpOperation op;
    op.region = m_activeRegion;
    op.center = m_anchor;
    op.horizontalAmount = -static_cast<double>(m_strength->value()) / 100.0;
    op.radius = m_radius->value();
    op.feather = 0.72;
    op.enabled = m_anchor.x() >= 0.0 && std::abs(op.horizontalAmount) > 1e-5;
    return op;
}

QPointF MainWindow::suggestedAnchor(WarpRegion region) const
{
    if (m_preview.isNull())
        return {-1.0, -1.0};
    const double x = m_preview.width() * 0.5;
    double y = 0.5;
    switch (region) {
    case WarpRegion::Face: y = 0.22; break;
    case WarpRegion::Shoulders: y = 0.38; break;
    case WarpRegion::Waist: y = 0.58; break;
    case WarpRegion::Hips: y = 0.70; break;
    case WarpRegion::Manual: y = 0.50; break;
    }
    return {x, m_preview.height() * y};
}

void MainWindow::selectRegion(int index)
{
    m_activeRegion = static_cast<WarpRegion>(m_region->itemData(index).toInt());
    auto it = std::find_if(m_operations.begin(), m_operations.end(),
        [this](const WarpOperation& item) { return item.region == m_activeRegion && item.mode == WarpMode::Width; });
    if (m_activeRegion == WarpRegion::Manual) {
        m_anchor = {-1.0, -1.0};
    } else if (it != m_operations.end()) {
        m_anchor = it->center;
        QSignalBlocker blocker(m_strength);
        m_strength->setValue(qRound(-it->horizontalAmount * 100.0));
        m_radius->setValue(qRound(it->radius));
    } else {
        m_anchor = suggestedAnchor(m_activeRegion);
        QSignalBlocker blocker(m_strength);
        m_strength->setValue(0);
    }
    m_canvas->setActiveAnchor(m_anchor);
    updatePreview();
}

void MainWindow::setAnchor(const QPointF& point)
{
    m_anchor = point;
    updatePreview();
}

void MainWindow::addManualStroke(const QPointF& start, const QPointF& end)
{
    if (m_source.isNull() || m_activeRegion != WarpRegion::Manual)
        return;
    WarpOperation stroke;
    stroke.mode = WarpMode::Push;
    stroke.region = WarpRegion::Manual;
    stroke.center = start;
    stroke.displacement = end - start;
    stroke.radius = m_radius->value();
    stroke.feather = 0.78;
    stroke.enabled = true;
    m_operations.push_back(stroke);
    m_anchor = start;
    updatePreview();
}

void MainWindow::resetEdits()
{
    m_operations.clear();
    m_strength->setValue(0);
    m_anchor = m_activeRegion == WarpRegion::Manual ? QPointF(-1.0, -1.0) : suggestedAnchor(m_activeRegion);
    updatePreview();
}
