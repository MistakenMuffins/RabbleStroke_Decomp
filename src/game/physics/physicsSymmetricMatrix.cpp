// The class PHYSICSsymmetricMatrix.

class type_info;
#pragma implementation "PHYSICSsymmetricMatrix"

#include "objects/object_table.h"
#include "physics/physics.h"

// Inverts the matrix with the Gauss-Jordan method, in a full copy of it. Returns whether that is possible.
// BUG: if it is not, the copy is never deleted.
int PHYSICSsymmetricMatrix::RS_invert()
{
    unsigned int column;
    float *full = new float[size * size];

    for (unsigned int row = 0; row < RS_getSize(); row++) {
        for (column = 0; column < RS_getSize(); column++) {
            if (column < row)
                full[row * size + column] = elements[RS_getIndex(column, row)];
            else
                full[row * size + column] = elements[RS_getIndex(row, column)];
        }
    }

    for (unsigned int i = 0; i < RS_getSize(); i++) {
        float pivot = full[i * size + i];
        if (pivot == 0.0f)
            return 0;

        float scale = 1.0f / pivot;
        full[i * size + i] = 1.0f;
        for (column = 0; column < RS_getSize(); column++)
            full[i * size + column] *= scale;

        for (unsigned int row = 0; row < RS_getSize(); row++) {
            if (row != i) {
                float factor = full[row * size + i];
                full[row * size + i] = 0.0f;
                for (column = 0; column < RS_getSize(); column++)
                    full[row * size + column] -= full[i * size + column] * factor;
            }
        }
    }

    for (unsigned int row = 0; row < RS_getSize(); row++) {
        unsigned int full_start = row * size;
        unsigned int start = RS_getRowStart(row);
        for (column = row; column < RS_getSize(); column++)
            elements[start + column] = full[full_start + column];
    }
    delete[] full;
    return 1;
}

// Multiplies the matrix with a number for each particle, or rather with three at once: x, y and z. Returns 0 if the sizes differ.
// BUG: the first of the two sums takes vector[row] instead of vector[column]. So an element beside the diagonal only counts for one of its
// two particles as it should.
int PHYSICSsymmetricMatrix::RS_multiply(const PHYSICSlargeVector &vector, PHYSICSlargeVector &result) const
{
    if (size != result.count)
        return 0;

    result.RS_clear();
    for (unsigned int row = 0; row < RS_getSize(); row++) {
        unsigned int start = RS_getRowStart(row);
        for (unsigned int column = row; column < RS_getSize(); column++) {
            result[row].RS_addScaled(vector[row], elements[start + column]);
            if (row != column)
                result[column].RS_addScaled(vector[row], elements[start + column]);
        }
    }
    return 1;
}

// Gives an element, whichever way round row and column are.
float &PHYSICSsymmetricMatrix::RS_get(unsigned int row, unsigned int column)
{
    if (row > column) {
        unsigned int old_row = row;
        row = column;
        column = old_row;
    }
    return elements[RS_getIndex(row, column)];
}

// Constructor of a symmetric matrix. Its elements are not set.
PHYSICSsymmetricMatrix::PHYSICSsymmetricMatrix(unsigned int size)
{
    this->size = size;
    element_count = size * (size + 1) / 2;
    elements = new float[element_count];
}

// Destructor of a symmetric matrix: frees its elements.
PHYSICSsymmetricMatrix::~PHYSICSsymmetricMatrix()
{
    delete[] elements;
}

// Changes the size of the matrix and makes it all 0.
void PHYSICSsymmetricMatrix::RS_resize(unsigned int new_size)
{
    delete[] elements;
    size = new_size;
    element_count = new_size * (new_size + 1) / 2;
    elements = new float[element_count];
    RS_clear();
}

// Makes all elements 0.
void PHYSICSsymmetricMatrix::RS_clear()
{
    RS_memSet(elements, 0, element_count * sizeof(float));
}

// Becomes the matrix that changes nothing: 1 from corner to corner, 0 beside that.
void PHYSICSsymmetricMatrix::RS_setIdentity()
{
    RS_memSet(elements, 0, element_count * sizeof(float));
    for (unsigned int i = 0; i < RS_getSize(); i++)
        elements[RS_getIndex(i, i)] = 1.0f;
}

// Subtracts another matrix. Returns 0 if the sizes differ.
int PHYSICSsymmetricMatrix::RS_subtract(const PHYSICSsymmetricMatrix &other)
{
    if (size != other.size)
        return 0;

    for (unsigned int i = 0; i < element_count; i++) {
        float amount = other.elements[i];
        elements[i] -= amount;
    }
    return 1;
}

// Multiplies all elements with a number.
void PHYSICSsymmetricMatrix::RS_scale(float scale)
{
    for (unsigned int i = 0; i < element_count; i++)
        elements[i] *= scale;
}
