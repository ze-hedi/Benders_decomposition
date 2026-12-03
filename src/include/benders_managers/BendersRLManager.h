#pragma once

#include <memory>
#include <string>
#include <vector>

#include <json/value.h>

#include "utilities/common/BendersStructsDatas.h"

class BendersIterationDataSender;

/*!
 * \class BendersRLManager
 * \brief Sends the state of each Benders iteration to the server running the RL loop, through a
 *  BendersIterationDataSender. Disabled when the url is empty, or when the project is built
 *  without libcurl (a warning is then logged once).
 *
 * Only meant for the process owning the master (rank 0 in MPI).
 */
class BendersRLManager
{
public:
    BendersRLManager(const std::string& url, Logger logger);
    ~BendersRLManager();

    BendersRLManager(const BendersRLManager&) = delete;
    BendersRLManager& operator=(const BendersRLManager&) = delete;

    [[nodiscard]] bool IsEnabled() const
    {
        return sender_ != nullptr;
    }

    /**
     * @brief Id of the run, sent to the server with its registration and every iteration
     */
    void SetInstanceId(const std::string& instance_id);

    /**
     * @brief Registers this run with the server (POST <url>/set_instances with its UUID), before
     *  its first iteration. No-op when disabled
     */
    void RegisterInstance();

    /**
     * @brief Tells the server that this run has stopped (POST <url>/end). No-op when disabled
     */
    void SendEnd();

    /**
     * @brief Builds the state of the iteration that just ended and POSTs it. No-op when disabled.
     *
     * @param data : data of the iteration, after the upper bound update
     * @param gathered_subproblem_data : subproblem data of the iteration, one map per rank
     * @param added_constraints : number of cuts added to the master during the iteration
     */
    void SendIterationData(const CurrentIterationData& data,
                           const std::vector<SubProblemDataMap>& gathered_subproblem_data,
                           int added_constraints);

    /// Server response to the last send; null when disabled or when the send failed
    [[nodiscard]] const Json::Value& LastResponse() const
    {
        return last_response_;
    }

private:
    std::unique_ptr<BendersIterationDataSender> sender_;
    Logger logger_;
    Json::Value last_response_;
};
