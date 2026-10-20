#include "dataimport_hdf5.h"
#include "pleview.h"

#include <QtWidgets>
#include <hdf5.h>


QString Hdf5Import::actionName() const {
    return "Import HDF5";
}

QString Hdf5Import::fileDialogFilter() const {
    return "HDF5 files (*.h5 *.hdf5 *.hdf *.he5)";
}


namespace {

//! HDF5 files start with this signature at offset 0, 512, 1024, 2048, ...
bool hasHdf5Signature(QIODevice * device) {
    static const QByteArray signature("\x89HDF\r\n\x1a\n", 8);
    for(qint64 offset = 0; offset < device->size() && offset <= (1 << 20); offset = (offset == 0) ? 512 : 2 * offset) {
        if(!device->seek(offset))
            return false;
        if(device->read(signature.size()) == signature)
            return true;
    }
    return false;
}


//! Closes an HDF5 handle when going out of scope
class Hdf5Handle {
public:
    Hdf5Handle(hid_t id, herr_t (*closeFunction)(hid_t)) : id(id), closeFunction(closeFunction) {}
    ~Hdf5Handle() { if(id >= 0) closeFunction(id); }
    Hdf5Handle(const Hdf5Handle &) = delete;
    Hdf5Handle & operator=(const Hdf5Handle &) = delete;
    hid_t id;
private:
    herr_t (*closeFunction)(hid_t);
};


QString shapeString(const QVector<hsize_t> &dims) {
    QStringList parts;
    foreach(hsize_t d, dims)
        parts << QString::number(d);
    return "(" + parts.join(", ") + ")";
}


//! A numeric dataset found in the file
struct DatasetInfo {
    QString path;           // full path, e.g. "/scan1/data/z"
    QVector<hsize_t> dims;
    QString type;           // e.g. "float64"

    QString name() const { return path.section('/', -1); }
    QString description() const {
        QStringList parts;
        foreach(hsize_t d, dims)
            parts << QString::number(d);
        return QString("%1   (%2, %3)").arg(path).arg(parts.isEmpty() ? QString("scalar") : parts.join(QString::fromUtf8(" × "))).arg(type);
    }
};


//! H5Lvisit callback: collect every numeric dataset, at any depth of the group hierarchy
herr_t collectDataset(hid_t group, const char * name, const H5L_info_t * info, void * data) {
    if(info->type != H5L_TYPE_HARD)
        return 0;

    Hdf5Handle dataset(H5Dopen2(group, name, H5P_DEFAULT), H5Dclose); // fails (quietly) for groups
    if(dataset.id < 0)
        return 0;

    Hdf5Handle type(H5Dget_type(dataset.id), H5Tclose);
    const H5T_class_t typeClass = H5Tget_class(type.id);
    if(typeClass != H5T_INTEGER && typeClass != H5T_FLOAT)
        return 0;

    Hdf5Handle space(H5Dget_space(dataset.id), H5Sclose);
    const int rank = H5Sget_simple_extent_ndims(space.id);
    if(rank < 0)
        return 0;

    DatasetInfo d;
    d.path = "/" + QString::fromUtf8(name);
    d.dims.resize(rank);
    H5Sget_simple_extent_dims(space.id, d.dims.data(), nullptr);
    d.type = QString("%1%2").arg(typeClass == H5T_FLOAT ? "float" : "int").arg(8 * H5Tget_size(type.id));
    static_cast<QVector<DatasetInfo>*>(data)->append(d);
    return 0;
}


QVector<DatasetInfo> listDatasets(hid_t file) {
    QVector<DatasetInfo> list;
    H5Lvisit(file, H5_INDEX_NAME, H5_ITER_INC, collectDataset, &list);
    return list;
}


/**
 * Default dataset for a role: "/name" if present, else the first dataset with
 * that name anywhere in the hierarchy. For z, else the first dataset with at
 * least two dimensions. An empty string stands for "0, 1, 2, ...".
 */
QString defaultDataset(const QVector<DatasetInfo> &list, const QString &name, bool isZ) {
    foreach(const DatasetInfo &d, list)
        if(d.path == "/" + name)
            return d.path;
    foreach(const DatasetInfo &d, list)
        if(d.name() == name)
            return d.path;
    if(isZ)
        foreach(const DatasetInfo &d, list)
            if(d.dims.size() >= 2)
                return d.path;
    return QString();
}


//! Records an error: shown to the user by the dialog and written to the log
bool fail(QString * error, const QString &message) {
    *error = message;
    Pleview::log()->warning(message);
    return false;
}


//! Read a numeric dataset, converting it to double
bool readDataset(hid_t file, const QString &path, QVector<double> * values, QVector<hsize_t> * dims, QString * error) {
    const QByteArray cpath = path.toUtf8();
    Hdf5Handle dataset(H5Dopen2(file, cpath.constData(), H5P_DEFAULT), H5Dclose);
    if(dataset.id < 0)
        return fail(error, QString("HDF5 file has no dataset \"%1\"").arg(path));

    Hdf5Handle type(H5Dget_type(dataset.id), H5Tclose);
    H5T_class_t typeClass = H5Tget_class(type.id);
    if(typeClass != H5T_INTEGER && typeClass != H5T_FLOAT)
        return fail(error, QString("HDF5 dataset \"%1\" is not numeric").arg(path));

    Hdf5Handle space(H5Dget_space(dataset.id), H5Sclose);
    int rank = H5Sget_simple_extent_ndims(space.id);
    if(rank < 0)
        return fail(error, QString("Cannot read the shape of HDF5 dataset \"%1\"").arg(path));
    dims->resize(rank);
    H5Sget_simple_extent_dims(space.id, dims->data(), nullptr);

    hssize_t count = H5Sget_simple_extent_npoints(space.id);
    if(count <= 0 || count > 100000000) // same sanity limit as the ASCII readers
        return fail(error, QString("HDF5 dataset \"%1\" has an unsupported number of elements (%2)").arg(path).arg(count));

    values->resize(count);
    if(H5Dread(dataset.id, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT, values->data()) < 0)
        return fail(error, QString("Error reading HDF5 dataset \"%1\"").arg(path));
    return true;
}


/**
 * Coordinates may be stored as a 2D dataset that repeats one 1D vector, e.g.
 * when the measurement software extends x, y and z row by row. Detect along
 * which axis the vector is repeated and replace the values by that vector.
 * Shapes like (n, 1) are treated as 1D.
 */
bool reduceToVector(const QString &path, QVector<double> * values, const QVector<hsize_t> &dims, QString * error) {
    if(dims.size() < 2)
        return true;
    if(dims.size() > 2)
        return fail(error, QString("HDF5 dataset \"%1\" has %2 dimensions; coordinates must be 1D or 2D")
                    .arg(path).arg(dims.size()));

    const qint64 rows = dims[0], cols = dims[1];
    if(rows == 1 || cols == 1)
        return true;

    const QVector<double> &v = *values;
    double maxAbs = 0;
    foreach(double d, v)
        maxAbs = qMax(maxAbs, qAbs(d));
    const double tolerance = 1e-6 * maxAbs; // absorbs rounding, not real differences

    // repeated rows: v[r][c] == v[0][c]
    double rowDeviation = 0;
    for(qint64 r = 1; r < rows; r++)
        for(qint64 c = 0; c < cols; c++)
            rowDeviation = qMax(rowDeviation, qAbs(v[r * cols + c] - v[c]));
    if(rowDeviation <= tolerance) {
        values->resize(cols);
        Pleview::log()->info(QString("HDF5 dataset \"%1\" of shape %2 repeats one row; using it as %3 values")
                             .arg(path).arg(shapeString(dims)).arg(cols));
        return true;
    }

    // repeated columns: v[r][c] == v[r][0]
    double colDeviation = 0;
    for(qint64 r = 0; r < rows; r++)
        for(qint64 c = 1; c < cols; c++)
            colDeviation = qMax(colDeviation, qAbs(v[r * cols + c] - v[r * cols]));
    if(colDeviation <= tolerance) {
        QVector<double> column(rows);
        for(qint64 r = 0; r < rows; r++)
            column[r] = v[r * cols];
        *values = column;
        Pleview::log()->info(QString("HDF5 dataset \"%1\" of shape %2 repeats one column; using it as %3 values")
                             .arg(path).arg(shapeString(dims)).arg(rows));
        return true;
    }

    return fail(error, QString("HDF5 dataset \"%1\" has shape %2 but is not one vector repeated "
                               "(rows differ by up to %3, columns by up to %4)")
                .arg(path).arg(shapeString(dims)).arg(rowDeviation).arg(colDeviation));
}


/**
 * Build the grid from the chosen datasets. An empty xPath or yPath means
 * indices 0, 1, 2, ..., with the length taken from the shape of z.
 */
std::unique_ptr<GridData2D> readGrid(hid_t file, const QString &xPath, const QString &yPath, const QString &zPath, QString * error) {
    const bool hasX = !xPath.isEmpty(), hasY = !yPath.isEmpty();

    QVector<double> xs, ys, zs;
    QVector<hsize_t> xdims, ydims, zdims;
    if(zPath.isEmpty()) {
        fail(error, "No dataset selected for z");
        return nullptr;
    }
    if(!readDataset(file, zPath, &zs, &zdims, error)
            || (hasX && (!readDataset(file, xPath, &xs, &xdims, error) || !reduceToVector(xPath, &xs, xdims, error)))
            || (hasY && (!readDataset(file, yPath, &ys, &ydims, error) || !reduceToVector(yPath, &ys, ydims, error))))
        return nullptr;

    qint64 nx = hasX ? xs.size() : -1, ny = hasY ? ys.size() : -1;
    if(!hasX || !hasY) {
        // take the missing size from the shape of z
        if(zdims.size() == 2) {
            const qint64 d0 = zdims[0], d1 = zdims[1];
            if(!hasX && !hasY) {
                ny = d0; nx = d1; // (ny, nx), as for 2D data in general
            }
            else if(!hasX)
                nx = (ny == d0) ? d1 : (ny == d1) ? d0 : -1;
            else
                ny = (nx == d1) ? d0 : (nx == d0) ? d1 : -1;
        }
        else {
            const qint64 total = zs.size();
            if(!hasX && !hasY) {
                ny = 1; nx = total; // a single spectrum
            }
            else if(!hasX)
                nx = (total % ny == 0) ? total / ny : -1;
            else
                ny = (total % nx == 0) ? total / nx : -1;
        }

        if(nx <= 0 || ny <= 0) {
            fail(error, QString("Dataset \"%1\" (z) has shape %2, which does not match the %3 values of \"%4\"")
                 .arg(zPath).arg(shapeString(zdims)).arg(hasX ? xs.size() : ys.size()).arg(hasX ? xPath : yPath));
            return nullptr;
        }

        if(!hasX) {
            xs.resize(nx);
            for(qint64 i = 0; i < nx; i++)
                xs[i] = i;
            Pleview::log()->info(QString("Using indices 0..%1 as x").arg(nx - 1));
        }
        if(!hasY) {
            ys.resize(ny);
            for(qint64 i = 0; i < ny; i++)
                ys[i] = i;
            Pleview::log()->info(QString("Using indices 0..%1 as y").arg(ny - 1));
        }
    }

    if(zdims.size() == 2 && zdims[0] == hsize_t(ny) && zdims[1] == hsize_t(nx)) {
        // z[iy][ix]: already the layout used by GridData2D
    }
    else if(zdims.size() == 2 && zdims[0] == hsize_t(nx) && zdims[1] == hsize_t(ny)) {
        // z[ix][iy]: transpose
        QVector<double> transposed(zs.size());
        for(qint64 ix = 0; ix < nx; ix++)
            for(qint64 iy = 0; iy < ny; iy++)
                transposed[iy * nx + ix] = zs[ix * ny + iy];
        zs = transposed;
    }
    else if(zdims.size() != 2 && zs.size() == nx * ny) {
        // flat data, x varies fastest
    }
    else {
        fail(error, QString("Dataset \"%1\" (z) has shape %2, which does not match %3 x values "
                            "and %4 y values; expected (%4, %3) or (%3, %4)")
             .arg(zPath).arg(shapeString(zdims)).arg(nx).arg(ny));
        return nullptr;
    }

    Pleview::log()->info(QString("Read %1 x %2 grid from HDF5 file").arg(nx).arg(ny));
    return std::unique_ptr<GridData2D>(new GridData2D(ys, xs, zs));
}


//! Lets the user choose which datasets are x, y and z
class DatasetDialog : public QDialog {
public:
    DatasetDialog(const QString &fileName, const QVector<DatasetInfo> &datasets, QWidget * parent)
        : QDialog(parent)
    {
        setWindowTitle("Import HDF5 file");
        QFormLayout * layout = new QFormLayout(this);

        QLabel * fileLabel = new QLabel(QFileInfo(fileName).fileName());
        fileLabel->setToolTip(fileName);
        layout->addRow("File:", fileLabel);

        xCombo = createCombo(datasets, true);
        yCombo = createCombo(datasets, true);
        zCombo = createCombo(datasets, false);
        layout->addRow("x:", xCombo);
        layout->addRow("y:", yCombo);
        layout->addRow("z (values):", zCombo);

        QDialogButtonBox * buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
        connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
        connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
        layout->addRow(buttons);
    }

    void select(const QString &x, const QString &y, const QString &z) {
        setCurrent(xCombo, x);
        setCurrent(yCombo, y);
        setCurrent(zCombo, z);
    }

    QString x() const { return xCombo->currentData().toString(); }
    QString y() const { return yCombo->currentData().toString(); }
    QString z() const { return zCombo->currentData().toString(); }

private:
    static QComboBox * createCombo(const QVector<DatasetInfo> &datasets, bool allowIndices) {
        QComboBox * combo = new QComboBox();
        if(allowIndices)
            combo->addItem("0, 1, 2, ...", QString());
        foreach(const DatasetInfo &d, datasets)
            combo->addItem(d.description(), d.path);
        combo->setSizeAdjustPolicy(QComboBox::AdjustToContents);
        return combo;
    }

    static void setCurrent(QComboBox * combo, const QString &path) {
        int index = combo->findData(path);
        if(index >= 0)
            combo->setCurrentIndex(index);
    }

    QComboBox *xCombo, *yCombo, *zCombo;
};

} // namespace


std::unique_ptr<GridData2D> Hdf5Import::read(QIODevice *device, bool interactive, QWidget *parent) {
    Q_UNUSED(interactive);

    if(!hasHdf5Signature(device))
        return nullptr; // not an HDF5 file; let other formats try

    Pleview::log()->info("Trying to read data using HDF5 format");

    // the HDF5 library needs a file name, not a stream
    QFileDevice * fileDevice = qobject_cast<QFileDevice*>(device);
    if(!fileDevice || fileDevice->fileName().isEmpty()) {
        Pleview::log()->warning("HDF5 data can only be read from a file on disk");
        return nullptr;
    }

    // report problems through the log rather than HDF5's own messages on stderr
    H5Eset_auto2(H5E_DEFAULT, nullptr, nullptr);

    const QString fileName = QDir::toNativeSeparators(QFileInfo(fileDevice->fileName()).absoluteFilePath());
    Hdf5Handle file(H5Fopen(fileName.toUtf8().constData(), H5F_ACC_RDONLY, H5P_DEFAULT), H5Fclose);
    if(file.id < 0) {
        Pleview::log()->warning("Cannot open HDF5 file " + fileName);
        return nullptr;
    }

    const QVector<DatasetInfo> datasets = listDatasets(file.id);
    if(datasets.isEmpty()) {
        Pleview::log()->warning("HDF5 file contains no numeric datasets");
        return nullptr;
    }

    QString xPath = defaultDataset(datasets, "x", false);
    QString yPath = defaultDataset(datasets, "y", false);
    QString zPath = defaultDataset(datasets, "z", true);
    QString error;

    if(Pleview::batchMode()) {
        if(zPath.isEmpty()) {
            Pleview::log()->warning("HDF5 file has no dataset \"z\" and no 2D dataset to use instead");
            return nullptr;
        }
        return readGrid(file.id, xPath, yPath, zPath, &error);
    }

    if(!parent)
        parent = QApplication::activeWindow();
    DatasetDialog dialog(fileName, datasets, parent);
    dialog.select(xPath, yPath, zPath);
    while(dialog.exec() == QDialog::Accepted) {
        std::unique_ptr<GridData2D> grid = readGrid(file.id, dialog.x(), dialog.y(), dialog.z(), &error);
        if(grid)
            return grid;
        QMessageBox::warning(parent, "Import HDF5 file", error + "\n\nPlease choose other datasets.");
    }

    Pleview::log()->info("HDF5 import cancelled");
    return nullptr;
}
