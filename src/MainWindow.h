#pragma once

#include "WarpEngine.h"

#include <QMainWindow>
#include <QImage>
#include <vector>

class ImageCanvas;
class QComboBox;
class QLabel;
class QSlider;
class QPushButton;

class MainWindow final : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void openImage();
    void exportImage();
    void updatePreview();
    void selectRegion(int index);
    void setAnchor(const QPointF& point);
    void addManualStroke(const QPointF& start, const QPointF& end);
    void resetEdits();

private:
    void buildUi();
    void applyDarkTheme();
    WarpOperation currentOperation() const;
    QPointF suggestedAnchor(WarpRegion region) const;

    ImageCanvas* m_canvas{};
    QComboBox* m_region{};
    QSlider* m_strength{};
    QSlider* m_radius{};
    QLabel* m_strengthValue{};
    QLabel* m_status{};
    QPushButton* m_reset{};
    QImage m_source;
    QImage m_preview;
    std::vector<WarpOperation> m_operations;
    QPointF m_anchor{-1.0, -1.0};
    WarpRegion m_activeRegion{WarpRegion::Face};
};
