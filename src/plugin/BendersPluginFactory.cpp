#include "plugin/BendersPluginFactory.h"

#include "plugin/NoOperationPlugin.h"

BendersPluginFactory::BendersPluginFactory(const BendersBaseOptions& options):
    options_(options)
{
}

std::shared_ptr<BendersPlugin> BendersPluginFactory::CreatePlugin(const CouplingMap& coupling_map,
                                                                  bool micro_iter,
                                                                  mpi::communicator* world,
                                                                  const Logger& logger)
{
    if (micro_iter)
    {
        std::vector<std::string> sub_names;
        for (auto& [sub_name, _]: coupling_map)
        {
            if (sub_name != options_.MASTER_NAME)
            {
                sub_names.push_back(sub_name);
            }
        }

        auto plugin_micro_iters = std::make_shared<Benders_MICRO_ITERS>(options_,
                                                                        coupling_map,
                                                                        world,
                                                                        logger);
        plugin_micro_iters->SetSubProblemIDs(sub_names);
        return plugin_micro_iters;
    }

    return std::make_shared<NoOperationPlugin>();
}
