#pragma once

#include <memory>

#include "implementations/BendersSequential.h"
#include "implementations/BendersMpi.h"
#include "utilities/options/BendersOptionsManager.h"

namespace BendersBuilders
{
/*!
 *  \brief Build a BendersSequential ready to launch from a study read by BendersOptionsManager.
 *
 *  Creates OUTPUTROOT and the run's outputs: a logger to the console and
 *  OUTPUTROOT/reportbenders.txt, a JSON writer to OUTPUTROOT/JSON_FILE (starting from the existing
 *  file in resume mode) and a math logger to OUTPUTROOT/benders_solver.log (and the console when
 *  LOG_LEVEL > 0). The manager's warnings are logged.
 */
std::unique_ptr<BendersSequential> BuildBendersSequential(const BendersOptionsManager& manager);

/*!
 *  \brief Clone of source writing its outputs to output_root
 */
std::unique_ptr<BendersSequential> CloneBendersSequential(const BendersSequential& source,
                                                          const std::filesystem::path& output_root);

/*!
 *  \brief Build a BendersMpi ready to launch on every rank of world.
 *
 *  Rank 0 gets the same outputs as BuildBendersSequential; the other ranks log and write nothing,
 *  so the ranks do not share the output files. Collective: every rank must call it.
 */
std::unique_ptr<BendersMpi> BuildBendersMpi(const BendersOptionsManager& manager,
                                            mpi::communicator world);

/*!
 *  \brief Clone of source on world, rank 0 writing its outputs to output_root. Collective
 */
std::unique_ptr<BendersMpi> CloneBendersMpi(const BendersMpi& source,
                                            const std::filesystem::path& output_root,
                                            mpi::communicator world);
} // namespace BendersBuilders
