#include "implementations/BendersParallelRunner.h"

#include <algorithm>
#include <exception>
#include <filesystem>
#include <string>
#include <thread>

#include "utilities/common/Uuid.h"
#include "utilities/input/BendersBuilder.h"

namespace
{
std::filesystem::path InstanceOutputRoot(const BendersOptionsManager& manager, int instance)
{
    return std::filesystem::path(manager.Options().OUTPUTROOT)
           / ("instance_" + std::to_string(instance));
}
} // namespace

BendersParallelRunner::BendersParallelRunner(const BendersOptionsManager& manager,
                                             int instances_count)
{
    const auto first = BendersBuilders::BuildBendersSequential(manager);
    first->ReadProblems();
    for (int i = 0; i < instances_count; ++i)
    {
        instances_.push_back(
          BendersBuilders::CloneBendersSequential(*first, InstanceOutputRoot(manager, i)));
        instances_.back()->SetInstanceId(NewUuid());
    }
}

BendersParallelRunner::BendersParallelRunner(const BendersOptionsManager& manager,
                                             int instances_count,
                                             const mpi::communicator& world)
{
    const auto first = BendersBuilders::BuildBendersMpi(manager, world);
    first->ReadProblems();
    for (int i = 0; i < instances_count; ++i)
    {
        // The instances exchange their messages concurrently: each needs its own communicator
        instances_.push_back(
          BendersBuilders::CloneBendersMpi(*first,
                                           InstanceOutputRoot(manager, i),
                                           mpi::communicator(world, mpi::comm_duplicate)));
        // Same id on every rank of the instance
        std::string instance_id = NewUuid();
        mpi::broadcast(world, instance_id, 0);
        instances_.back()->SetInstanceId(std::move(instance_id));
    }
}

void BendersParallelRunner::launch()
{
    std::vector<std::exception_ptr> errors(instances_.size());
    {
        std::vector<std::jthread> threads;
        for (size_t i = 0; i < instances_.size(); ++i)
        {
            threads.emplace_back(
              [this, &errors, i]
              {
                  try
                  {
                      instances_[i]->launch();
                  }
                  catch (...)
                  {
                      errors[i] = std::current_exception();
                  }
              });
        }
    }
    for (const auto& error: errors)
    {
        if (error)
        {
            std::rethrow_exception(error);
        }
    }
}

bool BendersParallelRunner::isExceptionRaised() const
{
    return std::ranges::any_of(instances_,
                               [](const auto& instance) { return instance->isExceptionRaised(); });
}

const std::vector<std::unique_ptr<BendersBase>>& BendersParallelRunner::Instances() const
{
    return instances_;
}
