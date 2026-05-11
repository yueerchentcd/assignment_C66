#include "ConvexHull.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

namespace {

// Signed cross product / orientation test.
// Positive means p3 is to the left of directed line p1 -> p2.
// This helper is used in the merge step to test tangent candidates.
double cross_value(const Point& p1, const Point& p2, const Point& p3)
{
    return (p2.x - p1.x) * (p3.y - p1.y)
         - (p2.y - p1.y) * (p3.x - p1.x);
}

// Append points from a polygonal hull while wrapping cyclically.
// The hull is stored without repeating the first point at the end, so this
// helper is useful when stitching two hull arcs together during merging.
void append_cyclic(const std::vector<Point>& poly,
                   std::size_t first,
                   std::size_t last,
                   std::vector<Point>& out)
{
    if (poly.empty()) {
        return;
    }

    std::size_t i {first};

    while (true) {
        if (out.empty() || !(out.back() == poly[i])) {
            out.push_back(poly[i]);
        }

        if (i == last) {
            break;
        }

        i = (i + 1) % poly.size();
    }
}

} // namespace

ConvexHull::ConvexHull(std::vector<Point>::iterator beg,
                       std::vector<Point>::iterator end)
    : points{beg, end}
{
}

std::vector<Point> ConvexHull::generate_hull()
{
    hull.clear();

    if (points.empty()) {
        return hull;
    }

    if (points.size() == 1) {
        hull = points;
        return hull;
    }

    // Build the lower part of the hull from left to right.
    // Points which create a clockwise or collinear turn are removed, since they
    // cannot be exterior vertices of the convex hull.
    std::vector<Point> lower;
    lower.reserve(points.size());

    for (const auto& p : points) {
        while (lower.size() >= 2 &&
               cross_prod(lower[lower.size() - 2], lower.back(), p)) {
            lower.pop_back();
        }
        lower.push_back(p);
    }

    // Build the upper part of the hull by scanning in the reverse direction.
    std::vector<Point> upper;
    upper.reserve(points.size());

    for (auto it = points.rbegin(); it != points.rend(); ++it) {
        while (upper.size() >= 2 &&
               cross_prod(upper[upper.size() - 2], upper.back(), *it)) {
            upper.pop_back();
        }
        upper.push_back(*it);
    }

    // Join lower and upper hulls. The first and last upper points are skipped
    // to avoid duplicating the two extreme x-coordinate points.
    hull.reserve(lower.size() + upper.size());

    for (const auto& p : lower) {
        hull.push_back(p);
    }

    for (std::size_t i {1}; i + 1 < upper.size(); ++i) {
        hull.push_back(upper[i]);
    }

    return hull;
}

void ConvexHull::merge_to_right(ConvexHull& right)
{
    // Ensure both objects already contain their local hulls before merging.
    if (hull.empty() && !points.empty()) {
        generate_hull();
    }

    if (right.hull.empty() && !right.points.empty()) {
        right.generate_hull();
    }

    if (right.hull.empty()) {
        return;
    }

    if (hull.empty()) {
        points = right.points;
        hull = right.hull;
        right.points.clear();
        right.hull.clear();
        return;
    }

    const double eps {1.0e-12};

    const auto left_rightmost = std::max_element(
        hull.begin(), hull.end(),
        [](const Point& a, const Point& b) { return a.x < b.x; });

    const auto right_leftmost = std::min_element(
        right.hull.begin(), right.hull.end(),
        [](const Point& a, const Point& b) { return a.x < b.x; });

    // Use a vertical line between the two adjacent hulls to rank candidate
    // tangents as upper or lower tangents.
    const double xm {0.5 * (left_rightmost->x + right_leftmost->x)};

    auto y_intersection = [xm, eps](const Point& a, const Point& b) {
        if (std::abs(b.x - a.x) < eps) {
            return 0.5 * (a.y + b.y);
        }

        return a.y + (b.y - a.y) * (xm - a.x) / (b.x - a.x);
    };

    // A valid upper tangent has every hull point below or on the line.
    auto all_below_or_on = [&](const Point& a, const Point& b) {
        for (const auto& p : hull) {
            if (cross_value(a, b, p) > eps) {
                return false;
            }
        }

        for (const auto& p : right.hull) {
            if (cross_value(a, b, p) > eps) {
                return false;
            }
        }

        return true;
    };

    // A valid lower tangent has every hull point above or on the line.
    auto all_above_or_on = [&](const Point& a, const Point& b) {
        for (const auto& p : hull) {
            if (cross_value(a, b, p) < -eps) {
                return false;
            }
        }

        for (const auto& p : right.hull) {
            if (cross_value(a, b, p) < -eps) {
                return false;
            }
        }

        return true;
    };

    std::size_t upper_left {};
    std::size_t upper_right {};
    std::size_t lower_left {};
    std::size_t lower_right {};

    bool found_upper {false};
    bool found_lower {false};

    double best_upper {-std::numeric_limits<double>::infinity()};
    double best_lower { std::numeric_limits<double>::infinity()};

    // Brute-force tangent search. Hulls are small compared with the full point
    // set, so testing every left/right hull vertex pair is acceptable here and
    // keeps the merge logic simple and robust.
    for (std::size_t i {0}; i < hull.size(); ++i) {
        for (std::size_t j {0}; j < right.hull.size(); ++j) {
            const double y_mid {y_intersection(hull[i], right.hull[j])};

            if (all_below_or_on(hull[i], right.hull[j]) &&
                y_mid > best_upper) {
                best_upper = y_mid;
                upper_left = i;
                upper_right = j;
                found_upper = true;
            }

            if (all_above_or_on(hull[i], right.hull[j]) &&
                y_mid < best_lower) {
                best_lower = y_mid;
                lower_left = i;
                lower_right = j;
                found_lower = true;
            }
        }
    }

    if (!found_upper || !found_lower) {
        throw std::runtime_error{"Could not find tangents while merging hulls"};
    }

    // Stitch the outer boundary using the lower tangent, the right hull arc,
    // the upper tangent, and the remaining left hull arc.
    std::vector<Point> merged_hull;
    merged_hull.reserve(hull.size() + right.hull.size());

    merged_hull.push_back(hull[lower_left]);

    append_cyclic(right.hull, lower_right, upper_right, merged_hull);

    if (!(merged_hull.back() == hull[upper_left])) {
        merged_hull.push_back(hull[upper_left]);
    }

    append_cyclic(hull,
                  (upper_left + 1) % hull.size(),
                  lower_left,
                  merged_hull);

    if (merged_hull.size() > 1 &&
        merged_hull.back() == merged_hull.front()) {
        merged_hull.pop_back();
    }

    hull = std::move(merged_hull);

    // Keep all original points in the merged object and empty the right object.
    points.insert(points.end(), right.points.begin(), right.points.end());
    right.points.clear();
    right.hull.clear();
}
