/**
 * @file point.h
 * @brief Class definition and utility declarations for Point objects.
 */

#ifndef POINT_H_OMJSZLDH
#define POINT_H_OMJSZLDH

#include <algorithm>
#include <format>
#include <fstream>
#include <iomanip>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

/**
 * @brief Simple structure to store the x and y coordinates of a point.
 */
struct Point {
    double x;    //!< x-coordinate
    double y;    //!< y-coordinate

    Point() = default;
    Point(double inx, double iny) : x{inx}, y{iny} {}

    // Compare two points by exact equality of both coordinates.
    bool operator==(const Point& rhs) const;
};

/**
 * @brief Overloaded output stream operator for writing a Point.
 */
inline std::ostream& operator<<(std::ostream& os, const Point& in)
{
    os << std::fixed << std::setw(9) << in.x
       << ", " << std::setw(9) << in.y;
    return os;
}

/**
 * @brief Specialisation of std::formatter so Point can be printed with std::print.
 */
template <>
struct std::formatter<Point> {
    constexpr auto parse(std::format_parse_context& ctx)
    {
        return ctx.begin();
    }

    template <typename FormatContext>
    auto format(const Point& p, FormatContext& ctx) const
    {
        std::ostringstream os;
        os << std::fixed
           << std::setw(9) << p.x
           << ", "
           << std::setw(9) << p.y;

        return std::format_to(ctx.out(), "{}", os.str());
    }
};

// Write all points in pts to the file named fn.
void write_to_file(std::string fn, std::vector<Point> pts);

// Return true if the cross product of (p2 - p1) and (p3 - p1)
// has negative or zero k-component.
bool cross_prod(Point p1, Point p2, Point p3);

// Sort points by increasing x-coordinate, using y-coordinate to break ties.
void sort_points(std::vector<Point>& points);

#endif
