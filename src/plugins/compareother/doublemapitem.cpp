#include "doublemapitem.h"
#include <QColor>


DoubleMapItem::DoubleMapItem(DoubleMapRenderThread * t) : MapItem(t), _doubleMapThread(t) {
}


DoubleMapItem * DoubleMapItem::createDoubleMapItem() {
    return new DoubleMapItem(new DoubleMapRenderThread());
}


void DoubleMapItem::setColor(int i, const QColor &color) {
    _doubleMapThread->setColor(i, color);
    clearCache();
}


void DoubleMapItem::setSecondData(std::shared_ptr<const GridData2D> data) {
    static_cast<DoubleMapRenderThread*>(mapThread)->setSecondData(data);
    thread->render(boundingRect(), QSize(200, 200));
    clearCache(); // there is no race condition here as queued slots execute in the same thread
}


DoubleMapItem::DoubleMapRenderThread::DoubleMapRenderThread(std::shared_ptr<const GridData2D> data) : MapRenderThread(data), d_data2(nullptr) {
    _color1 = qRgb(255, 55, 0);
    _color2 = qRgb(0, 200, 255);
}


void DoubleMapItem::DoubleMapRenderThread::setSecondData(std::shared_ptr<const GridData2D> data) {
    dataAbort = true; // tell the thread to pause and release dataMutex
    dataMutex.lock();
    dataAbort = false;

    d_data2 = data->clone();
    dataMutex.unlock();
    offlineRender();
}


void DoubleMapItem::DoubleMapRenderThread::setColor(int i, const QColor &color) {
    dataAbort = true; // tell the thread to pause and release dataMutex
    dataMutex.lock();
    dataAbort = false;

    if(i == 0)
        _color1 = color.rgb();
    else
        _color2 = color.rgb();

    dataMutex.unlock();
    offlineRender();
}


QImage DoubleMapItem::DoubleMapRenderThread::render(QRectF area, QSize resultSize) {
    QMutexLocker locker(&dataMutex);
    if(!d_data || resultSize.isEmpty())
        return QImage();
    if(!d_data2)
        return d_data->render(area, resultSize, d_colormap);

    // Render each dataset on its own grid with the common color map, then
    // use the gray level of each pixel as the weight of that dataset's color
    QImage im1 = d_data->render(area, resultSize, d_colormap);
    QImage im2 = d_data2->render(area, resultSize, d_colormap);
    if(im1.isNull() || im2.isNull())
        return im1;

    QImage result(resultSize, QImage::Format_ARGB32);
    for(int j = 0; j < resultSize.height(); j++) {
        const QRgb *line1 = reinterpret_cast<const QRgb*>(im1.constScanLine(j));
        const QRgb *line2 = reinterpret_cast<const QRgb*>(im2.constScanLine(j));
        QRgb *out = reinterpret_cast<QRgb*>(result.scanLine(j));
        for(int i = 0; i < resultSize.width(); i++) {
            bool in1 = qAlpha(line1[i]) != 0, in2 = qAlpha(line2[i]) != 0;
            if(!in1 && !in2) { // outside both datasets
                out[i] = qRgba(0, 0, 0, 0);
                continue;
            }
            int v = in1 ? qGray(line1[i]) : 0;
            int w = in2 ? qGray(line2[i]) : 0;
            out[i] = qRgb(qMin(255, (v*qRed(_color1) + w*qRed(_color2)) / 255),
                          qMin(255, (v*qGreen(_color1) + w*qGreen(_color2)) / 255),
                          qMin(255, (v*qBlue(_color1) + w*qBlue(_color2)) / 255));
        }
    }
    return result;
}
