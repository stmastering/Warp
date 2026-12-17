#include "WarpEngine.h"

#include <QtTest>

class WarpEngineTests final : public QObject {
    Q_OBJECT

private slots:
    void emptyOperationsPreserveImage();
    void zeroStrengthPreservesImage();
    void pushStrokeMovesImageContent();
    void disabledOperationIsIgnored();
};

void WarpEngineTests::emptyOperationsPreserveImage()
{
    QImage source(32, 24, QImage::Format_ARGB32);
    source.fill(QColor(30, 80, 140));
    const QImage result = WarpEngine::render(source, {});
    QCOMPARE(result, source);
}

void WarpEngineTests::zeroStrengthPreservesImage()
{
    QImage source(32, 24, QImage::Format_ARGB32);
    for (int y = 0; y < source.height(); ++y)
        for (int x = 0; x < source.width(); ++x)
            source.setPixelColor(x, y, QColor(x * 7, y * 9, (x + y) * 3));

    WarpOperation operation;
    operation.mode = WarpMode::Width;
    operation.center = QPointF(16, 12);
    operation.radius = 20;
    operation.horizontalAmount = 0.0;

    QCOMPARE(WarpEngine::render(source, {operation}), source);
}

void WarpEngineTests::pushStrokeMovesImageContent()
{
    QImage source(64, 32, QImage::Format_ARGB32);
    source.fill(Qt::black);
    source.setPixelColor(24, 16, Qt::white);

    WarpOperation operation;
    operation.mode = WarpMode::Push;
    operation.center = QPointF(24, 16);
    operation.displacement = QPointF(8, 0);
    operation.radius = 16;
    operation.feather = 0.2;

    const QImage result = WarpEngine::render(source, {operation});
    QVERIFY(result != source);
    QVERIFY(result.pixelColor(32, 16).red() > 200);
}

void WarpEngineTests::disabledOperationIsIgnored()
{
    QImage source(32, 24, QImage::Format_ARGB32);
    source.fill(Qt::darkGreen);

    WarpOperation operation;
    operation.mode = WarpMode::Push;
    operation.enabled = false;
    operation.displacement = QPointF(10, 0);
    operation.center = QPointF(16, 12);

    QCOMPARE(WarpEngine::render(source, {operation}), source);
}

QTEST_APPLESS_MAIN(WarpEngineTests)
#include "WarpEngineTests.moc"
