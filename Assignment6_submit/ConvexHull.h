/**
 * @file ConvexHull.h
 * @brief Class definition for the ConvexHull class used in Assignment 6.
 */

#ifndef CONVEXHULL_H_AONEGHY7
#define CONVEXHULL_H_AONEGHY7

#include <vector>
#include "point.h"

class ConvexHull
{
    public:
        // Construct a ConvexHull object from a sorted half-open range [beg, end).
        ConvexHull(std::vector<Point>::iterator beg,
                   std::vector<Point>::iterator end);

        ConvexHull() = default;
        ~ConvexHull() = default;

        ConvexHull(const ConvexHull&) = default;
        ConvexHull(ConvexHull&&) = default;
        ConvexHull& operator=(const ConvexHull&) = default;
        ConvexHull& operator=(ConvexHull&&) = default;

        // Merge an adjacent hull on the right into the current hull.
        void merge_to_right(ConvexHull& right);

        // Generate the convex hull for the stored points.
        std::vector<Point> generate_hull();

        std::vector<Point> get_points() const
        {
            return points;
        }

        std::vector<Point> get_hull() const
        {
            return hull;
        }

    private:
        // All points owned by this object, expected to be sorted by x then y.
        std::vector<Point> points;

        // Points lying on the convex hull boundary.
        std::vector<Point> hull;
};

#endif
