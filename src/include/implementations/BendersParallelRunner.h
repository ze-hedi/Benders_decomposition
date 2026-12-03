#pragma once

#include <memory>
#include <vector>

#include "implementations/BendersBase.h"
#include "utilities/mpi_utilities/CommonMpi.h"
#include "utilities/options/BendersOptionsManager.h"

/*!
 * \class BendersParallelRunner
 * \brief Runs several Benders at once, one thread each, reading the MPS only once: a first
 *  Benders reads the problems, every instance is a clone of it writing to
 *  OUTPUTROOT/instance_<i>
 */
class BendersParallelRunner
{
public:
    /**
     * @brief Sequential instances
     */
    BendersParallelRunner(const BendersOptionsManager& manager, int instances_count);

    /**
     * @brief MPI instances, each on its own duplicate of world. Collective; MPI must be
     *  initialized with mpi::threading::multiple
     */
    BendersParallelRunner(const BendersOptionsManager& manager,
                          int instances_count,
                          const mpi::communicator& world);

    /**
     * @brief Launches every instance on its own thread and waits for them all
     *
     * @throws the first exception an instance raised outside of its run (its run's are logged)
     */
    void launch();

    [[nodiscard]] bool isExceptionRaised() const;
    [[nodiscard]] const std::vector<std::unique_ptr<BendersBase>>& Instances() const;

private:
    std::vector<std::unique_ptr<BendersBase>> instances_;
};
