#include "configdialog.h"

#include <QtGui>


ColorDock::ColorDock(Engine *engine) {
    QFrame * frame = new QFrame();
    QHBoxLayout * layout = new QHBoxLayout();


    // The widget edits its own copy of the color map; keep it in sync with the
    // engine in both directions (setColorMap() ignores unchanged maps, so this
    // does not loop)
    std::shared_ptr<ColorMap> colorMap = engine->ptr_colorMap();
    configWidget = new ColorMapConfig(this, colorMap, false);
    connect(colorMap.get(), &ColorMap::valueChanged, engine, [engine, colorMap] {
        engine->setColorMap(*colorMap);
    });
    connect(engine, &Engine::colorMapChanged, colorMap.get(), [colorMap](const ColorMap &map) {
        if(*colorMap != map)
            *colorMap = map;
    });
    configWidget->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Maximum);
    layout->addWidget(configWidget);

    frame->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Maximum);
    frame->setLayout(layout);

    setWidget(frame);
    setWindowTitle("Color scale");
    toggleViewAction()->setIcon(QIcon(":/icons/actions/colormap.png"));
    setFeatures(QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable | QDockWidget::DockWidgetVerticalTitleBar);
}


XSectionDock::XSectionDock(Engine * engine) {
    QFrame * frame = new QFrame();
    QFormLayout *layout = new QFormLayout;

    QString axisName[2] = {QString("vertical"), QString("horizontal")};

    for(int axis = 0; axis < 2; axis++) {
        widthEdit[axis] = new QSpinBox(this);
        widthEdit[axis]->setValue(engine->crossSectionWidth(axis));
        widthEdit[axis]->setMinimum(1);
        widthEdit[axis]->setMaximum(10000);
        widthEdit[axis]->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Maximum);

        layout->addRow("Pixels for " + axisName[axis] + " section", widthEdit[axis]);

        QFrame * line = new QFrame();
        line->setFrameShape(QFrame::HLine);
        layout->addRow(line);
    }
    frame->setLayout(layout);
    setWidget(frame);

    connect(widthEdit[0], SIGNAL(valueChanged(int)), this, SLOT(xXsectionChanged(int)));
    connect(widthEdit[1], SIGNAL(valueChanged(int)), this, SLOT(yXsectionChanged(int)));
    connect(this, SIGNAL(xsectionChanged(int,int)), engine, SLOT(setCrossSectionWidth(int,int)));

    setWindowTitle("Cross-section");
    toggleViewAction()->setIcon(QIcon(":/icons/actions/configureXsection.svg"));
    setFeatures(QDockWidget::DockWidgetClosable | QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable | QDockWidget::DockWidgetVerticalTitleBar);
}


void XSectionDock::xXsectionChanged(int width) {
    emit xsectionChanged(0, width);
}


void XSectionDock::yXsectionChanged(int width) {
    emit xsectionChanged(1, width);
}

