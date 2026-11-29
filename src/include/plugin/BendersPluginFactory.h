#pragma once

#include <memory>

#include "plugin/Benders_MICRO_ITERS.h"
#include "plugin/BendersPlugin.h"
#include "utilities/common/common.h"
#include "utilities/interfaces/ILogger.h"

/*
    Factory to create the plugin needed in benders callbacks.
*/
class BendersPluginFactory
{
public:
    /*
        Constructor
        @inputs :
            - options : study options
    */
    explicit BendersPluginFactory(const BendersBaseOptions& options);

    /*
        This method will be called to instantiate the benders plugin
        @inputs :
            - coupling_map : coupling map
            - micro_iter : boolean to check if Micro iterations is needed to build the right plugin
            - world : given to the micro iterations plugin library, nullptr without MPI
            - logger : benders logger
    */
    std::shared_ptr<BendersPlugin> CreatePlugin(const CouplingMap& coupling_map,
                                                bool micro_iter,
                                                mpi::communicator* world,
                                                const Logger& logger);

private:
    const BendersBaseOptions& options_;
};
