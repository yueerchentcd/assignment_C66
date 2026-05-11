/**
 * @file assignment6b.cc
 * @brief Main function for 5614 Assignment 6 Part 2.
 */

#include <print>
#include <vector>
#include <random>
#include <functional>
#include <iomanip>
#include <fstream>
#include <algorithm>
#include <chrono>
#include <future>
#include <cstddef>

#include "point.h"
#include "ConvexHull.h"

// Use below two lines to seed from random device.
std::random_device rd;
std::default_random_engine rng {rd()};

// Use the below with some seed for a fixed seed.
// std::default_random_engine rng {1234};

const auto policy = std::launch::async;
// const auto policy = std::launch::deferred;

int main()
{
    // You can change number of points if you want for timing purposes.
    const std::size_t n {10'000'000};

    std::vector<Point> points(n);

    auto gaussian_rv {
        std::bind(std::normal_distribution<> {0.0, 1.0}, std::ref(rng))
    };

    // Assign random coordinates to each point.
    for (auto& p : points) {
        p.x = gaussian_rv();
        p.y = gaussian_rv();
    }

    // Sort points by increasing x-coordinate, then y-coordinate.
    sort_points(points);

    // Serial convex hull calculation.
    ConvexHull CH {std::begin(points), std::end(points)};

    auto start = std::chrono::steady_clock::now();
    CH.generate_hull();
    auto end = std::chrono::steady_clock::now();

    std::println(
        "Serial time: {}ms\n",
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()
    );

    write_to_file(std::string("points.txt"), CH.get_points());
    write_to_file(std::string("serial.txt"), CH.get_hull());

    // -------------------------------------------------------------------------
    // Parallel version: split the sorted points into three adjacent subranges.
    // -------------------------------------------------------------------------

    const auto one_third {points.size() / 3U};
    const auto two_thirds {2U * one_third};

    auto first {std::begin(points)};
    auto split_one {
        first + static_cast<std::vector<Point>::difference_type>(one_third)
    };
    auto split_two {
        first + static_cast<std::vector<Point>::difference_type>(two_thirds)
    };
    auto last {std::end(points)};

    ConvexHull CH_left {first, split_one};
    ConvexHull CH_mid {split_one, split_two};
    ConvexHull CH_right {split_two, last};

    start = std::chrono::steady_clock::now();

    {
        // Pass the member function and the object pointer explicitly.
        auto fut_left {
            std::async(policy, &ConvexHull::generate_hull, &CH_left)
        };

        auto fut_mid {
            std::async(policy, &ConvexHull::generate_hull, &CH_mid)
        };

        auto fut_right {
            std::async(policy, &ConvexHull::generate_hull, &CH_right)
        };

        // get() waits for completion and propagates any exception.
        fut_left.get();
        fut_mid.get();
        fut_right.get();
    }

    write_to_file(std::string("left_hull.txt"), CH_left.get_hull());
    write_to_file(std::string("mid_hull.txt"), CH_mid.get_hull());
    write_to_file(std::string("right_hull.txt"), CH_right.get_hull());

    CH_left.merge_to_right(CH_mid);
    write_to_file(std::string("after_first_merge.txt"), CH_left.get_hull());

    CH_left.merge_to_right(CH_right);
    write_to_file(std::string("after_second_merge.txt"), CH_left.get_hull());

    end = std::chrono::steady_clock::now();

    std::println(
        "Parallelised time {}ms\n",
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count()
    );

    return 0;
}
