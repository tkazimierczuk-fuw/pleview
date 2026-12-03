#include <QtAlgorithms>
#include <iostream>

#include "variablewidget.h"
#include "signalmerger.h"


VariableWidget::VariableWidget(VariablePool * varPool, QWidget * parent) : QFrame(parent), varPool(varPool) {
    _layout = new QGridLayout();
    this->setLayout(_layout);
    connect(&_optionMapper, SIGNAL(mappedString(QString)), this, SLOT(optionsRequested(QString)));
    connect(&_editMapper, SIGNAL(mappedString(QString)), this, SLOT(editingFinished(QString)));
    updateVariables();

    SignalMerger *valueMerger = new SignalMerger(this), *variableMerger = new SignalMerger(this);

    connect(varPool, SIGNAL(currentValuesChanged()), valueMerger, SLOT(merge()));
    connect(valueMerger, SIGNAL(merged()), this, SLOT(updateValues()));
    connect(varPool, SIGNAL(variablesChanged()), variableMerger, SLOT(merge()));
    connect(variableMerger, SIGNAL(merged()), this, SLOT(updateVariables()));

}


VariableWidget::Item VariableWidget::findItem(const QString &name) {
    foreach(Item item, _varWidgets)
        if(item.label->text() == name)
            return item;

    return Item(0,0,0);
}


VariableWidget::Item VariableWidget::createItem(int fitvarIndex) {
    QString name = (*varPool)[fitvarIndex].name;
    QLabel * label = new QLabel(name);
    QLineEdit * edit = new QLineEdit(QString::number(varPool->currentValues()[name]));
    edit->setValidator(new QDoubleValidator(this));
    QToolButton * button = new QToolButton();
    button->setIcon(QIcon(":icons/actions/gear.svg"));

    _optionMapper.setMapping(button, name);
    connect(button, SIGNAL(clicked()), &_optionMapper, SLOT(map()));
    _editMapper.setMapping(edit, name);
    connect(edit, SIGNAL(editingFinished()), &_editMapper, SLOT(map()));

    Item item(label, edit, button);
    item.fitVarIndex = fitvarIndex;
    return item;
}


void VariableWidget::clear() {
    varPool->clear();
}


void VariableWidget::editingFinished(const QString &name) {
    Item item = findItem(name);
    if(item.isValid()) {
        varPool->setCurrentValue(name, item.edit->text().toDouble());
    }
}


void VariableWidget::copy(const Item & item, bool errors, bool withAxis) {
    const Variable &var = (*varPool)[item.fitVarIndex];
    const QVector<double> &vec = errors ? var.errors : var.values;

    // A Row variable has one value per x pixel, a Col variable one per y pixel
    QVector<double> axis;
    std::shared_ptr<const GridData2D> data = _engine ? _engine->data() : nullptr;
    if(withAxis && data) {
        if(var.type == Variable::Row)
            axis = data->xValues();
        else if(var.type == Variable::Col)
            axis = data->yValues();
    }

    // Scientific notation with 9 significant digits, so that small values are not rounded to 0
    QString string;
    for(int i = 0; i < vec.size(); i++) {
        if(withAxis)
            string += (i < axis.size() ? QString::number(axis[i], 'e', 8) : QString::number(i)) + '\t';
        string += QString::number(vec[i], 'e', 8) + '\n';
    }
    QApplication::clipboard()->setText(string);
}


void VariableWidget::optionsRequested(const QString &name) {
    Item item = findItem(name);
    if(!item.isValid())
        return;

    QAction copyAll(QIcon(":icons/actions/edit-copy.svg"), "Copy for all spectra", this);
    QAction copyWithAxis(QIcon(":icons/actions/edit-copy.svg"), "Copy for all spectra (including axis values)", this);
    QAction copyErrorsOnly(QIcon(":icons/actions/edit-copy.svg"), "Copy uncertainity for all spectra", this);
    QAction pasteAll(QIcon(":icons/actions/edit-paste.svg"), "Paste for all spectra", this);
    QAction setAll("Set value for all spectra", this);
    QAction setValueByMouse("Set value by mouse click", this);
    QAction fixAll("Fix for all spectra", this);
    if((*varPool)[item.fitVarIndex].fixed)
        fixAll.setText("Release (unfix) for all spectra");
    QList<QAction*> list;
    list.append(&copyAll);
    list.append(&copyWithAxis);
    list.append(&copyErrorsOnly);
    list.append(&pasteAll);
    list.append(&setAll);
    list.append(&setValueByMouse);
    list.append(&fixAll);
    QAction * action = QMenu::exec(list, item.optionButton->mapToGlobal(QPoint(0,0)), 0, item.optionButton);
    if(action == &copyAll) {
        copy(item, false, false);
    } else if(action == &copyWithAxis) {
        copy(item, false, true);
    } else if(action == &copyErrorsOnly) {
        copy(item, true, false);
    } else if (action == &pasteAll) {
        QMessageBox::critical(this, "Not implemented", "Feature not implemented yet");
    } else if(action == &fixAll) {
        (*varPool)[item.fitVarIndex].fixed = !(*varPool)[item.fitVarIndex].fixed;
    } else if(action == &setAll) {
        double value;
        bool ok;
        QString svalue = QInputDialog::getText(this, "Set value", "Set value for all spectra:",QLineEdit::Normal, "0", &ok);
        if(!ok)
            return;
        value = svalue.toDouble(&ok);
        if(!ok)
            return;
        (*varPool)[item.fitVarIndex].values.fill(value);
        varPool->setCurrentValue((*varPool)[item.fitVarIndex].name, value); // notify about the value change
    } else if (action == &setValueByMouse) {
        mouseActiveName = item.label->text();
    }
}


// Not optimal implementation !!! Some flicker can be avoided
void VariableWidget::updateVariables() {
    foreach(Item item, _varWidgets) {
        delete item.label;
        delete item.edit;
        delete item.optionButton;
    }

    _varWidgets.clear();

    for(int i = 0; i < varPool->size(); i++) {
        Item item = createItem(i);
        _varWidgets.append(item);
    }

    std::sort(_varWidgets.begin(), _varWidgets.end());

    for(int i = 0; i < _varWidgets.size(); i++) {
        _layout->addWidget(_varWidgets[i].label, i, 0);
        _layout->addWidget(_varWidgets[i].edit, i, 1);
        _layout->addWidget(_varWidgets[i].optionButton, i, 2);
    }
}


void VariableWidget::updateValues() {
    QMap<QString, double> currentValues = varPool->currentValues();
    foreach(Item item, _varWidgets)
        item.edit->setText(QString::number( currentValues.value(item.label->text(), qSNaN())));
}


QString VariableWidget::focusedParameter() const {
    foreach(Item item, _varWidgets) {
        if(item.edit->hasFocus())
            return item.label->text();
    }
    return QString();
}

