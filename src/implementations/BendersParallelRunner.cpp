#include "implementations/BendersParallelRunner.h"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <string>
#include <thread>

#include "utilities/common/Uuid.h"
#include "utilities/input/BendersBuilder.h"

namespace {
std::filesystem::path
InstanceOutputRoot(const std::filesystem::path &output_root, int instance) {
  return output_root / ("instance_" + std::to_string(instance));
}
} // namespace

BendersParallelRunner::BendersParallelRunner(
    const BendersOptionsManager &manager, int instances_count) {
  auto first = BendersBuilders::BuildBendersSequential(manager);
  first->ReadProblems();
  clone_ = [&first = *first, output_root = std::filesystem::path(
                                 manager.Options().OUTPUTROOT)](int i) {
    return BendersBuilders::CloneBendersSequential(
        first, InstanceOutputRoot(output_root, i));
  };
  first_ = std::move(first);
  for (int i = 0; i < instances_count; ++i) {
    ids_.push_back(NewUuid());
  }
  MakeInstances();
}

BendersParallelRunner::BendersParallelRunner(
    const BendersOptionsManager &manager, int instances_count,
    const mpi::communicator &world) {
  auto first = BendersBuilders::BuildBendersMpi(manager, world);
  first->ReadProblems();
  // The instances exchange their messages concurrently: each needs its own
  // communicator
  clone_ = [&first = *first,
            output_root = std::filesystem::path(manager.Options().OUTPUTROOT),
            world](int i) {
    return BendersBuilders::CloneBendersMpi(
        first, InstanceOutputRoot(output_root, i),
        mpi::communicator(world, mpi::comm_duplicate));
  };
  first_ = std::move(first);
  for (int i = 0; i < instances_count; ++i) {
    // Same id on every rank of the instance
    std::string instance_id = NewUuid();
    mpi::broadcast(world, instance_id, 0);
    ids_.push_back(std::move(instance_id));
  }
  MakeInstances();
}

void BendersParallelRunner::MakeInstances() {
  instances_.clear();
  for (int i = 0; i < static_cast<int>(ids_.size()); ++i) {
    instances_.push_back(clone_(i));
    instances_.back()->SetInstanceId(ids_[i]);
  }
}

void BendersParallelRunner::Reset() { MakeInstances(); }

void BendersParallelRunner::launch() {
  std::vector<std::exception_ptr> errors(instances_.size());
  {
    std::vector<std::jthread> threads;
    for (size_t i = 0; i < instances_.size(); ++i) {
      threads.emplace_back([this, &errors, i] {
        try {
          instances_[i]->launch();
        } catch (...) {
          errors[i] = std::current_exception();
        }
      });
    }
  }
  for (const auto &error : errors) {
    if (error) {
      std::rethrow_exception(error);
    }
  }
}

bool BendersParallelRunner::isExceptionRaised() const {
  return std::ranges::any_of(instances_, [](const auto &instance) {
    return instance->isExceptionRaised();
  });
}

const std::vector<std::unique_ptr<BendersBase>> &
BendersParallelRunner::Instances() const {
  return instances_;
}
