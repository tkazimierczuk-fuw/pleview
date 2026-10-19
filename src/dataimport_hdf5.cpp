#include "dataimport_hdf5.h"
#include "pleview.h"

#include <hdf5.h>


QString Hdf5Import::actionName() const {
    return "Import HDF5 (datasets x, y, z)";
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


/**
 * Read a numeric dataset from the root group, converting it to double.
 * On failure, logs a warning and returns false.
 */
bool readDataset(hid_t file, const char * name, QVector<double> * values, QVector<hsize_t> * dims) {
    if(H5Lexists(file, name, H5P_DEFAULT) <= 0) {
        Pleview::log()->warning(QString("HDF5 file has no dataset \"%1\" in the root group").arg(name));
        return false;
    }

    Hdf5Handle dataset(H5Dopen2(file, name, H5P_DEFAULT), H5Dclose);
    if(dataset.id < 0) {
        Pleview::log()->warning(QString("Cannot open \"%1\" in the HDF5 file (is it a dataset?)").arg(name));
        return false;
    }

    Hdf5Handle type(H5Dget_type(dataset.id), H5Tclose);
    H5T_class_t typeClass = H5Tget_class(type.id);
    if(typeClass != H5T_INTEGER && typeClass != H5T_FLOAT) {
        Pleview::log()->warning(QString("HDF5 dataset \"%1\" is not numeric").arg(name));
        return false;
    }

    Hdf5Handle space(H5Dget_space(dataset.id), H5Sclose);
    int rank = H5Sget_simple_extent_ndims(space.id);
    if(rank < 0) {
        Pleview::log()->warning(QString("Cannot read the shape of HDF5 dataset \"%1\"").arg(name));
        return false;
    }
    dims->resize(rank);
    H5Sget_simple_extent_dims(space.id, dims->data(), nullptr);

    hssize_t count = H5Sget_simple_extent_npoints(space.id);
    if(count <= 0 || count > 100000000) { // same sanity limit as the ASCII readers
        Pleview::log()->warning(QString("HDF5 dataset \"%1\" has an unsupported number of elements (%2)").arg(name).arg(count));
        return false;
    }

    values->resize(count);
    if(H5Dread(dataset.id, H5T_NATIVE_DOUBLE, H5S_ALL, H5S_ALL, H5P_DEFAULT, values->data()) < 0) {
        Pleview::log()->warning(QString("Error reading HDF5 dataset \"%1\"").arg(name));
        return false;
    }
    return true;
}


QString shapeString(const QVector<hsize_t> &dims) {
    QStringList parts;
    foreach(hsize_t d, dims)
        parts << QString::number(d);
    return "(" + parts.join(", ") + ")";
}


/**
 * Coordinates may be stored as a 2D dataset that repeats one 1D vector, e.g.
 * when the measurement software extends x, y and z row by row. Detect along
 * which axis the vector is repeated and replace the values by that vector.
 * Shapes like (n, 1) are treated as 1D. Returns false (and logs why) if the
 * dataset is not a repeated vector.
 */
bool reduceToVector(const char * name, QVector<double> * values, const QVector<hsize_t> &dims) {
    if(dims.size() < 2)
        return true;
    if(dims.size() > 2) {
        Pleview::log()->warning(QString("HDF5 dataset \"%1\" has %2 dimensions; coordinates must be 1D or 2D")
                                .arg(name).arg(dims.size()));
        return false;
    }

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
                             .arg(name).arg(shapeString(dims)).arg(cols));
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
                             .arg(name).arg(shapeString(dims)).arg(rows));
        return true;
    }

    Pleview::log()->warning(QString("HDF5 dataset \"%1\" has shape %2 but is not one vector repeated "
                                    "(rows differ by up to %3, columns by up to %4)")
                            .arg(name).arg(shapeString(dims)).arg(rowDeviation).arg(colDeviation));
    return false;
}

} // namespace


std::unique_ptr<GridData2D> Hdf5Import::read(QIODevice *device, bool interactive, QWidget *parent) {
    Q_UNUSED(interactive);
    Q_UNUSED(parent);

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

    QVector<double> xs, ys, zs;
    QVector<hsize_t> xdims, ydims, zdims;
    if(!readDataset(file.id, "x", &xs, &xdims)
            || !readDataset(file.id, "y", &ys, &ydims)
            || !readDataset(file.id, "z", &zs, &zdims))
        return nullptr;

    if(!reduceToVector("x", &xs, xdims) || !reduceToVector("y", &ys, ydims))
        return nullptr;

    const qint64 nx = xs.size(), ny = ys.size();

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
        Pleview::log()->warning(QString("HDF5 dataset \"z\" has shape %1, which does not match "
                                        "%2 x values and %3 y values; expected (%3, %2) or (%2, %3)")
                                .arg(shapeString(zdims)).arg(nx).arg(ny));
        return nullptr;
    }

    Pleview::log()->info(QString("Read %1 x %2 grid from HDF5 file").arg(nx).arg(ny));
    return std::unique_ptr<GridData2D>(new GridData2D(ys, xs, zs));
}
