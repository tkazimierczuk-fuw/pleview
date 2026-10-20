#ifndef DATAIMPORT_HDF5_H
#define DATAIMPORT_HDF5_H

#include <QtGui>

#include "dataimport.h"

/**
 * Reads HDF5 files. A dialog lists all numeric datasets, at any depth of the
 * group hierarchy, and lets the user choose x, y and z; x and y may also be
 * indices 0, 1, 2, .... Defaults are "/x", "/y" and "/z", else datasets with
 * these names anywhere in the file (for z, else the first 2D dataset). In
 * batch mode (--convert) the defaults are used without asking.
 *
 * The datasets are interpreted as follows:
 *  - "x": coordinates along the x axis (nx values),
 *  - "y": coordinates along the y axis (ny values),
 *  - "z": values on the grid, either a 2D dataset of shape (ny, nx) as
 *         written by numpy/h5py for z[iy, ix] (also used by matplotlib's
 *         pcolormesh), a 2D dataset of shape (nx, ny), or a flat dataset
 *         of nx*ny values with x varying fastest.
 * For a square grid (nx == ny), shape (ny, nx) is assumed.
 *
 * "x" and "y" are optional: a missing one is replaced by indices 0, 1, 2, ...
 * with its length taken from the shape of "z" (if both are missing, a 2D z is
 * read as (ny, nx) and a flat z as a single spectrum).
 *
 * "x" and "y" may also be 2D datasets that repeat one vector along rows or
 * columns, as produced by software that extends all three datasets during
 * a measurement; the repeated vector is then used.
 */
class Hdf5Import : public ImportFormat {
public:
    QString fileDialogFilter() const override;
    QString actionName() const override;
    std::unique_ptr<GridData2D> read(QIODevice * device, bool interactive, QWidget * parent) override;
    int formatId() const override { return 10; }
};

#endif // DATAIMPORT_HDF5_H
