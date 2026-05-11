/**
 * @file assignment6a.cc
 * @brief Parallel dot product using std::async and std::packaged_task.
 *
 * This program compares a serial std::inner_product calculation with two
 * manual parallel versions.  The vector is split into three blocks, each block
 * computes a partial dot product, and the partial results are summed.
 */

#include <vector>
#include <print>
#include <chrono>
#include <functional>
#include <random>
#include <algorithm>
#include <thread>
#include <future>
#include <numeric>
#include <stdexcept>

// Change this one line to std::launch::deferred when comparing launch policies.
// const auto policy = std::launch::async;
const auto policy = std::launch::deferred;

int main()
{
    const int n {50'000'000};
    const unsigned number_of_threads {3};

    if (number_of_threads == 0 || n < static_cast<int>(number_of_threads)) {
        throw std::runtime_error("Invalid number of threads for vector size.");
    }

    std::random_device rd {};
    std::default_random_engine engine {rd()};

    // std::ref keeps the same random engine state while filling both vectors.
    auto normal_rv = std::bind(std::normal_distribution<>{}, std::ref(engine));

    std::vector<double> v1(n);
    std::vector<double> v2(n);

    std::generate(std::begin(v1), std::end(v1), normal_rv);
    std::generate(std::begin(v2), std::end(v2), normal_rv);

    std::println("Num hardware threads = {}", std::thread::hardware_concurrency());

    const int block_size {n / static_cast<int>(number_of_threads)};

    auto v1_begin = std::begin(v1);
    auto v2_begin = std::begin(v2);

    auto v1_split1 = v1_begin + block_size;
    auto v1_split2 = v1_begin + 2 * block_size;

    auto v2_split1 = v2_begin + block_size;
    auto v2_split2 = v2_begin + 2 * block_size;

    // Generic lambda wrapping std::inner_product, as suggested in the assignment.
    auto partial_dot = [](auto first1, auto last1, auto first2) -> double {
        return std::inner_product(first1, last1, first2, 0.0);
    };

    /* ------------------------------ Serial version ------------------------------ */

    auto start = std::chrono::steady_clock::now();

    double serial_dot {
        std::inner_product(std::begin(v1), std::end(v1), std::begin(v2), 0.0)
    };

    auto end = std::chrono::steady_clock::now();

    std::println("Dot product (serial). Answer = {}", serial_dot);
    std::println("Elapsed time : {}ms\n",
                 std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count());

    /* ------------------------------ std::async version ------------------------------ */

    start = std::chrono::steady_clock::now();

    auto fut1 = std::async(policy, partial_dot, v1_begin,  v1_split1, v2_begin);
    auto fut2 = std::async(policy, partial_dot, v1_split1, v1_split2, v2_split1);

    // The final block runs to end(v1), so it also handles any remainder.
    auto fut3 = std::async(policy, partial_dot, v1_split2, std::end(v1), v2_split2);

    double async_dot {fut1.get() + fut2.get() + fut3.get()};

    end = std::chrono::steady_clock::now();

    std::println("Dot product parallel deferred: dot_prod = {}", async_dot);
    std::println("Elapsed time : {}ms\n",
                 std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count());

    /* ---------------------- std::packaged_task + std::thread version ---------------------- */

    start = std::chrono::steady_clock::now();

    using Iterator = std::vector<double>::iterator;
    using Task = std::packaged_task<double(Iterator, Iterator, Iterator)>;

    Task task1 {partial_dot};
    Task task2 {partial_dot};
    Task task3 {partial_dot};

    // Futures must be obtained before the packaged_tasks are moved into threads.
    auto future1 = task1.get_future();
    auto future2 = task2.get_future();
    auto future3 = task3.get_future();

    std::thread thread1 {std::move(task1), v1_begin,  v1_split1, v2_begin};
    std::thread thread2 {std::move(task2), v1_split1, v1_split2, v2_split1};
    std::thread thread3 {std::move(task3), v1_split2, std::end(v1), v2_split2};

    thread1.join();
    thread2.join();
    thread3.join();

    double packaged_task_dot {future1.get() + future2.get() + future3.get()};

    end = std::chrono::steady_clock::now();

    std::println("Dot Product parallel threads & packaged task = {}", packaged_task_dot);
    std::println("Elapsed time : {}ms\n",
                 std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count());

    return 0;
}
