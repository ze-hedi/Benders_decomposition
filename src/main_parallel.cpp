// Entry point: benders_parallel <input_root> <instances_count> [episodes_count]
//   Runs instances_count Benders of the study at once, one thread each, reading
//   its MPS only once. Instance i writes its outputs to
//   OUTPUTROOT/instance_<i>. ALGORITHM = MPI is launched with mpiexec. The
//   studies are run episodes_count times (default 1), each instance keeping its
//   id.
#include <iostream>
#include <string>

#include "implementations/BendersParallelRunner.h"
#include "utilities/options/OptionsReader.h"

namespace {
// Runs the studies again once they all ended, each instance keeping its id
void RunEpisodes(BendersParallelRunner &runner, int episodes_count) {
  for (int episode = 0; episode < episodes_count; ++episode) {
    if (episode > 0) {
      runner.Reset();
    }
    runner.launch();
  }
}

int Run(const BendersOptionsManager &manager, int instances_count,
        int episodes_count, int argc, char **argv) {
  switch (manager.Options().ALGORITHM) {
  case BendersAlgorithm::SEQUENTIAL: {
    BendersParallelRunner runner(manager, instances_count);
    RunEpisodes(runner, episodes_count);
    // launch() logs the errors of the runs and still writes their outputs
    return runner.isExceptionRaised() ? 1 : 0;
  }
  case BendersAlgorithm::MPI: {
    // The instances communicate from their own threads. Outlives the runner:
    // MPI is finalized when it is destroyed
    const mpi::environment environment(argc, argv, mpi::threading::multiple);
    if (environment.thread_level() < mpi::threading::multiple) {
      std::cerr
          << "error: the MPI library does not support MPI_THREAD_MULTIPLE\n";
      return 1;
    }
    BendersParallelRunner runner(manager, instances_count, mpi::communicator());
    RunEpisodes(runner, episodes_count);
    return runner.isExceptionRaised() ? 1 : 0;
  }
  }
  return 1;
}
} // namespace

int main(int argc, char **argv) {
  if (argc != 3 && argc != 4) {
    std::cerr << "usage: " << argv[0]
              << " <input_root> <instances_count> [episodes_count]\n";
    return 1;
  }

  try {
    const BendersOptionsManager manager(argv[1]);
    const int episodes_count = argc == 4 ? std::stoi(argv[3]) : 1;
    return Run(manager, std::stoi(argv[2]), episodes_count, argc, argv);
  } catch (const OptionsError &error) {
    std::cerr << "Invalid study: " << error.what() << "\n";
    return 1;
  } catch (const std::exception &error) {
    std::cerr << "error: " << error.what() << "\n";
    return 1;
  }
}
