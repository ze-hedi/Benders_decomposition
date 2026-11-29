#pragma once

#include <cstdint>

/*!
 * \struct SolveStats
 * \brief Statistics reported by the solver for one or several solves, for benchmarking.
 *  Each iteration counter only grows with the algorithms that use it (simplex, barrier,
 *  first order as PDLP, branch and bound)
 */
struct SolveStats
{
    double solve_time = 0.; /*!< time spent in the solver, in seconds, as it reports it */
    int64_t simplex_iterations = 0;
    int64_t barrier_iterations = 0;
    int64_t first_order_iterations = 0;
    int64_t node_count = 0;

    SolveStats& operator+=(const SolveStats& other)
    {
        solve_time += other.solve_time;
        simplex_iterations += other.simplex_iterations;
        barrier_iterations += other.barrier_iterations;
        first_order_iterations += other.first_order_iterations;
        node_count += other.node_count;
        return *this;
    }

    // Boost.Serialization hook used by the MPI exchange; needs no Boost header here
    template<class Archive>
    void serialize(Archive& ar, const unsigned int /*version*/)
    {
        ar & solve_time;
        ar & simplex_iterations;
        ar & barrier_iterations;
        ar & first_order_iterations;
        ar & node_count;
    }
};
