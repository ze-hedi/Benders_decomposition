#include "benders_managers/BendersRLManager.h"

#include <utility>

#ifdef BENDERS_WITH_RL
#include "utilities/rl/BendersIterationDataSender.h"
#else
// Complete type for the unique_ptr destructor; never instantiated
class BendersIterationDataSender
{
};
#endif

BendersRLManager::BendersRLManager(const std::string& url, Logger logger):
    logger_(std::move(logger))
{
    if (url.empty())
    {
        return;
    }
#ifdef BENDERS_WITH_RL
    sender_ = std::make_unique<BendersIterationDataSender>(url);
#else
    if (logger_)
    {
        logger_->display_message("RL_SERVER_URL is set but the project was built without libcurl:"
                                 " no iteration data is sent");
    }
#endif
}

BendersRLManager::~BendersRLManager() = default;

void BendersRLManager::SetInstanceId([[maybe_unused]] const std::string& instance_id)
{
#ifdef BENDERS_WITH_RL
    if (sender_)
    {
        sender_->SetInstanceId(instance_id);
    }
#endif
}

void BendersRLManager::RegisterInstance()
{
#ifdef BENDERS_WITH_RL
    if (!sender_)
    {
        return;
    }
    if (sender_->SetInstance().isNull() && logger_)
    {
        logger_->display_message("RL server: could not register instance "
                                 + sender_->InstanceId());
    }
#endif
}

void BendersRLManager::SendEnd()
{
#ifdef BENDERS_WITH_RL
    if (!sender_)
    {
        return;
    }
    if (sender_->SendEnd().isNull() && logger_)
    {
        logger_->display_message("RL server: could not send the end of instance "
                                 + sender_->InstanceId());
    }
#endif
}

void BendersRLManager::SendIterationData(
  [[maybe_unused]] const CurrentIterationData& data,
  [[maybe_unused]] const std::vector<SubProblemDataMap>& gathered_subproblem_data,
  [[maybe_unused]] int added_constraints)
{
#ifdef BENDERS_WITH_RL
    if (!sender_)
    {
        return;
    }
    sender_->SetBoundaries(data.master.lb, data.cuts.ub, data.control.it);
    sender_->SetSubProblemData(gathered_subproblem_data);
    // DECISION: no SetDuals in MPI. Each rank only holds its own subproblems' duals; sending
    // them to rank 0 needs an extra gather, so their norm stays 0 in the state for now
    sender_->SetMasterSolveTime(data.master.timer_master);
    sender_->UpdateAddedConstraints(added_constraints);
    sender_->BuildStateVector();
    last_response_ = sender_->Send();
#endif
}
