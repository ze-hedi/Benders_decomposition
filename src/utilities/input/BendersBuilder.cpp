#include "utilities/input/BendersBuilder.h"

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "utilities/common/BendersMethod.h"
#include "utilities/interfaces/Clock.h"
#include "utilities/logger/Master.h"
#include "utilities/logger/MathLogger.h"
#include "utilities/logger/User.h"
#include "utilities/logger/UserFile.h"
#include "utilities/output/JsonWriter.h"
#include "utilities/output/VoidWriter.h"

namespace
{
// Console plus OUTPUTROOT/reportbenders.txt
Logger BuildLogger(const BendersBaseOptions& options)
{
    auto logger = std::make_shared<xpansion::logger::Master>();
    logger->addLogger(std::make_shared<xpansion::logger::User>(std::cout));
    logger->addLogger(std::make_shared<xpansion::logger::UserFile>(
      std::filesystem::path(options.OUTPUTROOT) / "reportbenders.txt"));
    return logger;
}

// OUTPUTROOT/JSON_FILE; a resumed run starts from the existing file content
std::shared_ptr<Output::OutputWriter> BuildWriter(const BendersBaseOptions& options)
{
    const auto json_file = std::filesystem::path(options.OUTPUTROOT) / options.JSON_FILE;
    if (IsResume(options.RESTART_MODE) && std::filesystem::exists(json_file))
    {
        return std::make_shared<Output::JsonWriter>(json_file, get_json_file_content(json_file));
    }
    return std::make_shared<Output::JsonWriter>(std::make_shared<Clock>(), json_file);
}

// OUTPUTROOT/benders_solver.log, plus the console when LOG_LEVEL > 0
std::shared_ptr<MathLoggerDriver> BuildMathLogger(const BendersBaseOptions& options)
{
    auto driver = std::make_shared<MathLoggerDriver>();
    driver->add_logger(std::make_shared<MathLoggerFile>(
      BENDERSMETHOD::BENDERS,
      std::filesystem::path(options.OUTPUTROOT) / "benders_solver.log"));
    if (options.LOG_LEVEL > 0)
    {
        driver->add_logger(std::make_shared<MathLoggerOstream>(BENDERSMETHOD::BENDERS));
    }
    return driver;
}

struct Outputs
{
    Logger logger;
    std::shared_ptr<Output::OutputWriter> writer;
    std::shared_ptr<MathLoggerDriver> math_logger;
};

// Rank 0 writes to OUTPUTROOT, the other ranks log and write nothing
Outputs BuildMpiOutputs(const BendersBaseOptions& options,
                        const mpi::communicator& world,
                        const std::vector<std::string>& warnings)
{
    if (world.rank() != BendersMpi::RANK_0)
    {
        return {std::make_shared<xpansion::logger::Master>(),
                std::make_shared<Output::VoidWriter>(),
                std::make_shared<MathLoggerDriver>()};
    }
    std::filesystem::create_directories(options.OUTPUTROOT);
    auto logger = BuildLogger(options);
    for (const auto& warning: warnings)
    {
        logger->display_message(warning);
    }
    return {logger, BuildWriter(options), BuildMathLogger(options)};
}
} // namespace

namespace BendersBuilders
{
std::unique_ptr<BendersSequential> BuildBendersSequential(const BendersOptionsManager& manager)
{
    const auto& options = manager.Options();
    std::filesystem::create_directories(options.OUTPUTROOT);

    auto logger = BuildLogger(options);
    for (const auto& warning: manager.Warnings())
    {
        logger->display_message(warning);
    }

    return std::make_unique<BendersSequential>(options,
                                               manager.Coupling(),
                                               logger,
                                               BuildWriter(options),
                                               BuildMathLogger(options));
}

std::unique_ptr<BendersSequential> CloneBendersSequential(const BendersSequential& source,
                                                          const std::filesystem::path& output_root)
{
    auto options = source.Options();
    options.OUTPUTROOT = output_root.string();
    std::filesystem::create_directories(options.OUTPUTROOT);

    return source.clone(options,
                        BuildLogger(options),
                        BuildWriter(options),
                        BuildMathLogger(options));
}

std::unique_ptr<BendersMpi> BuildBendersMpi(const BendersOptionsManager& manager,
                                            mpi::communicator world)
{
    const auto& options = manager.Options();
    auto outputs = BuildMpiOutputs(options, world, manager.Warnings());
    return std::make_unique<BendersMpi>(options,
                                        manager.Coupling(),
                                        outputs.logger,
                                        outputs.writer,
                                        std::move(world),
                                        outputs.math_logger);
}

std::unique_ptr<BendersMpi> CloneBendersMpi(const BendersMpi& source,
                                            const std::filesystem::path& output_root,
                                            mpi::communicator world)
{
    auto options = source.Options();
    options.OUTPUTROOT = output_root.string();
    auto outputs = BuildMpiOutputs(options, world, {});
    return source.clone(options,
                        outputs.logger,
                        outputs.writer,
                        std::move(world),
                        outputs.math_logger);
}
} // namespace BendersBuilders
