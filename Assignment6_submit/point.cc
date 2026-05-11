/**
 * @file point.cc
 * @brief Function definitions for Point utilities used in Assignment 6 Q2.
 */

#include "point.h"

#include <stdexcept>

bool Point::operator==(const Point& rhs) const
{
    return x == rhs.x && y == rhs.y;
}

bool cross_prod(Point p1, Point p2, Point p3)
{
    const double v1x {p2.x - p1.x};
    const double v1y {p2.y - p1.y};

    const double v2x {p3.x - p1.x};
    const double v2y {p3.y - p1.y};

    // The determinant is the k-component of (p2 - p1) x (p3 - p1).
    // Its sign gives the orientation of the three points.
    const double determinant {v1x * v2y - v1y * v2x};

    // The assignment asks for true when the orientation is negative
    // or zero, where zero corresponds to collinear points.
    return determinant <= 0.0;
}

void sort_points(std::vector<Point>& points)
{
    // Sort by x-coordinate first. If the x-values are equal, use the
    // y-coordinate to give a deterministic ordering.
    auto compare_points = [](const Point& lhs, const Point& rhs) {
        if (lhs.x == rhs.x) {
            return lhs.y < rhs.y;
        }

        return lhs.x < rhs.x;
    };

    std::sort(std::begin(points), std::end(points), compare_points);
}

void write_to_file(std::string fn, std::vector<Point> pts)
{
    std::ofstream out_file {fn};

    if (!out_file) {
        throw std::runtime_error {"Could not open output file: " + fn};
    }

    // Each line contains one point, using the formatting defined in point.h.
    for (const auto& p : pts) {
        out_file << p << '\n';
    }
}
