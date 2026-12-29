// The class PHYSICSlargeVector.

class type_info;
#pragma implementation "PHYSICSlargeVector"

#include "objects/object_table.h"
#include "physics/physics.h"

// Becomes (a + b) * one number of scales for each particle: the first, second or third one, by axis. Returns 0 if the sizes differ.
int PHYSICSlargeVector::RS_setScaledSum(const PHYSICSlargeVector &a, const PHYSICSlargeVector &b, const PHYSICSlargeVector &scales, unsigned int axis)
{
    if (count != a.count || count != b.count || count != scales.count)
        return 0;

    switch (axis) {
    case 0:
        for (unsigned int i = 0; i < count; i++)
            (*this)[i].RS_setScaledSum(a[i], b[i], scales[i].u.values[0]);
        break;
    case 1:
        for (unsigned int i = 0; i < count; i++)
            (*this)[i].RS_setScaledSum(a[i], b[i], scales[i].u.values[1]);
        break;
    case 2:
        for (unsigned int i = 0; i < count; i++)
            (*this)[i].RS_setScaledSum(a[i], b[i], scales[i].u.values[2]);
        break;
    }
    return 1;
}

// Becomes (a - b) * scale for each particle. Returns 0 if the sizes differ.
int PHYSICSlargeVector::RS_setScaledDifference(const PHYSICSlargeVector &a, const PHYSICSlargeVector &b, float scale)
{
    if (count != a.count || count != b.count)
        return 0;

    for (unsigned int i = 0; i < count; i++)
        (*this)[i].RS_setScaledDifference(a[i], b[i], scale);
    return 1;
}

PHYSICSlargeVector::PHYSICSlargeVector(unsigned int count)
{
    this->count = count;
    items = new Vec3[count];
    RS_clear();
}

// Destructor of a vector for each particle: frees them.
PHYSICSlargeVector::~PHYSICSlargeVector()
{
    delete[] items;
}

// Makes all vectors 0.
void PHYSICSlargeVector::RS_clear()
{
    RS_memSet(items, 0, count * sizeof(Vec3));
}

// Changes how many vectors there are. keeps_items: the ones that are there stay, else all are left unset. New ones are never set.
void PHYSICSlargeVector::RS_resize(unsigned int new_count, int keeps_items)
{
    if (!keeps_items) {
        delete[] items;
        items = new Vec3[new_count];
    } else {
        Vec3 *new_items = new Vec3[new_count];
        unsigned int kept_count = new_count;
        if (count < new_count)
            kept_count = count;
        for (unsigned int i = 0; i < kept_count; i++)
            new_items[i] = items[i];
        delete[] items;
        items = new_items;
    }
    count = new_count;
}

// Becomes start + direction * scale for each particle. BUG: it goes on if only one of the two sizes fits.
void PHYSICSlargeVector::RS_setAlong(const PHYSICSlargeVector &start, const PHYSICSlargeVector &direction, float scale)
{
    if (count != start.count && count != direction.count)
        return;

    for (unsigned int i = 0; i < count; i++)
        (*this)[i].RS_setAlong(start[i], direction[i], scale);
}
