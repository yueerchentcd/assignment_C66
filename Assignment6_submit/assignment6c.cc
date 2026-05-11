/**
 * @file assignment6c.cc
 * @brief Skeleton code for Q3 of 5614 Assignment 6
 *          You will use the below code to price a fixed strike arithmetic asian option
 *          There is a bit of information in this question on how to implement generation
 *          of random numbers for parallel processes. See the Assignment document for a
 *          very brief introduction. The main purpose of this is to use some of Boost.MPI
 *          and Boost.Serialization libraries
 *          Note that I have made the simplification that delta_t=1 so that it drops out
 *          of any equations. The average is taken over the values at the end of each timestep.
 *          This would correspond to taking the average of the end-of-year values.
 *          Note also that this is somewhat of a "toy" example.
 *
 *          Most of the code is done for you. Look for the three "TODO"s
 *
 * @author R. Morrin
 * @version 1.0
 * @date 2026-04-06
 */
#include <boost/mpi.hpp>
#include <boost/random.hpp>
#include <boost/serialization/valarray.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <random>
#include <print>
#include <valarray>

struct Stats {
    double mean {};
    double variance {};
    double in_the_money {};
    unsigned processor_rank {};

    // Serialize all data members so Boost.MPI can send Stats objects.
    template <class Archive>
    void serialize(Archive& ar, const unsigned int)
    {
        ar & mean;
        ar & variance;
        ar & in_the_money;
        ar & processor_rank;
    }
};

// Struct to hold simulation parameters. You won't have to change this
struct Parameters
{
    double S0 {100};                    //!< Initial Value/price
    unsigned T  {10};                   //!< Maturity.  End time.
    double sigma {0.3};                 //!< Volatility
    double mu {0.00};                   //!< Drift term
    double strike {105};                //!< Strike
    unsigned paths_per_proc {10'000'000};  //!< Number of paths per process
};

int main()
{
    Parameters params;

    // Set up your MPI
    boost::mpi::environment env;
    boost::mpi::communicator world;

    // Populate seeds from random device
    std::valarray<std::uint32_t> seeds(10);
    if (world.rank() == 0) {
        std::random_device rd;
        for (auto& i : seeds) {
            i = rd();
        }
    }

    // Broadcast seeds from proc 0 to other processes
    boost::mpi::broadcast(world, seeds, 0);

    // ranlux48_base better for skipping ahead.
    std::ranlux48_base gen;

    // Seed the generator
    std::seed_seq seed_sequence {std::begin(seeds), std::end(seeds)};
    gen.seed(seed_sequence);

    // Use Boost's normal distribution for the random shocks.
    boost::random::normal_distribution<double> dist {0.0, 1.0};

    unsigned block_size {params.paths_per_proc * params.T};

    // Skip ahead so each process uses a different block of random numbers.
    const auto skip {
        static_cast<unsigned long long>(world.rank()) *
        static_cast<unsigned long long>(block_size)
    };
    gen.discard(skip);

    auto rng {std::bind(dist, std::ref(gen))};
    Stats proc_stats;       // Holds statistics for each process

    { // Dummy braces to reduce scope of valarrays so that they are cleaned up when not needed
        std::valarray<double> vals(params.S0, params.paths_per_proc);
        std::valarray<double> payoff(0.0, params.paths_per_proc);
        std::valarray<double> random_numbers(0.0, params.paths_per_proc);

        std::valarray<double> path_sum(0.0, params.paths_per_proc);

        const double drift {params.mu - 0.5 * params.sigma * params.sigma};

        // Simulate prices at t = 1, ..., T and accumulate them for the arithmetic average.
        for (unsigned t {0}; t < params.T; ++t) {
            std::generate(std::begin(random_numbers), std::end(random_numbers), rng);
            vals *= std::exp(drift + params.sigma * random_numbers);
            path_sum += vals;
        }

        std::valarray<double> average_price {
            path_sum / static_cast<double>(params.T)
        };

        payoff = average_price - params.strike;
        payoff[payoff < 0.0] = 0.0;

        const double mean {
            payoff.sum() / static_cast<double>(params.paths_per_proc)
        };

        const double second_moment {
            (payoff * payoff).sum() / static_cast<double>(params.paths_per_proc)
        };

        const auto itm_count {
            std::count_if(std::begin(payoff), std::end(payoff),
                          [](double x) { return x > 0.0; })
        };

        proc_stats.mean = mean;
        proc_stats.variance = second_moment - mean * mean;
        proc_stats.in_the_money =
            static_cast<double>(itm_count) / static_cast<double>(params.paths_per_proc);
        proc_stats.processor_rank = static_cast<unsigned>(world.rank());
    }

    // Send each process's Stats back to process 0 and print individual results.
    if (world.rank() == 0) {
        std::println("On Processor 0        : Payoff {:.6f} Variance {:.4f} ITM {:.7f}",
                     proc_stats.mean,
                     proc_stats.variance,
                     proc_stats.in_the_money);

        for (int source {1}; source < world.size(); ++source) {
            Stats received_stats;
            world.recv(source, 0, received_stats);

            std::println("Received from Processor {}: Payoff {:.6f} Variance {:.4f} ITM {:.7f}",
                         received_stats.processor_rank,
                         received_stats.mean,
                         received_stats.variance,
                         received_stats.in_the_money);
        }
    }
    else {
        world.send(0, 0, proc_stats);
    }

    return 0;
}
