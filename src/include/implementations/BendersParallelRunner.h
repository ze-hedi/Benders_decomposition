#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "implementations/BendersBase.h"
#include "utilities/mpi_utilities/CommonMpi.h"
#include "utilities/options/BendersOptionsManager.h"

/*!
 * \class BendersParallelRunner
 * \brief Runs several Benders at once, one thread each, reading the MPS only
 * once: a first Benders reads the problems, every instance is a clone of it
 * writing to OUTPUTROOT/instance_<i>
 */
class BendersParallelRunner {
public:
  /**
   * @brief Sequential instances
   */
  BendersParallelRunner(const BendersOptionsManager &manager,
                        int instances_count);

  /**
   * @brief MPI instances, each on its own duplicate of world. Collective; MPI
   * must be initialized with mpi::threading::multiple
   */
  BendersParallelRunner(const BendersOptionsManager &manager,
                        int instances_count, const mpi::communicator &world);

  /**
   * @brief Launches every instance on its own thread and waits for them all
   *
   * @throws the first exception an instance raised outside of its run (its
   * run's are logged)
   */
  void launch();

  /**
   * @brief Rebuilds every instance from the problems read at construction,
   * keeping its id, so that launch() runs the studies again. Collective in MPI
   */
  void Reset();

  [[nodiscard]] bool isExceptionRaised() const;
  [[nodiscard]] const std::vector<std::unique_ptr<BendersBase>> &
  Instances() const;

private:
  void MakeInstances();

  // Reads the problems once; the instances are its clones
  std::unique_ptr<BendersBase> first_;
  // Clones first_ into instance i
  std::function<std::unique_ptr<BendersBase>(int)> clone_;
  std::vector<std::string> ids_;
  std::vector<std::unique_ptr<BendersBase>> instances_;
};
