#pragma once

#include <map>
#include <string>
#include <vector>

#include <json/value.h>

#include "solvers/SubproblemSolver.h"
#include "utilities/benders_managers_utilities/SubproblemCut.h"

/*!
 * \class BendersIterationDataSender
 * \brief Builds the state of a Benders iteration and POSTs it, as JSON, to the /train endpoint of
 *  the server running the RL loop. Intended to be called at the end of each iteration (rank 0
 *  only). Ported from antares-xpansion.
 *
 * Call SetBoundaries() before Send() each iteration to update lb, ub, and delta_ub.
 *
 * The id of the Benders run (SetInstanceId()) is registered with SetInstance() and sent with
 * every iteration, so that the server can tell the runs apart.
 */
class BendersIterationDataSender
{
public:
    /**
     * @param url : base url of the server, e.g. "http://localhost:8080"
     */
    explicit BendersIterationDataSender(std::string url = "http://localhost:8080");

    void SetInstanceId(std::string instance_id);
    [[nodiscard]] const std::string& InstanceId() const;

    /**
     * @brief POSTs {"instance_id": "<uuid>"} to <url>/set_instances, to register this run with
     *  the server before its first iteration. Returns the parsed server response, an empty
     *  Json::Value on failure (logged to stderr)
     */
    [[nodiscard]] Json::Value SetInstance() const;

    /**
     * @brief POSTs {"instance_id": "<uuid>", "end": true} to <url>/end, once the run has stopped.
     *  Returns the parsed server response, an empty Json::Value on failure (logged to stderr)
     */
    [[nodiscard]] Json::Value SendEnd() const;

    /**
     * @brief Updates lb, ub and their deltas with the previous iteration (0 on iteration 1),
     *  and stores lb, ub and gap as previous values for the next call
     */
    void SetBoundaries(double lb, double ub, int num_it);

    /**
     * @brief Computes, per subproblem, the violation (subproblem_cost -
     *  single_subpb_costs_under_approx), the cost and the norm of the subgradient, then the
     *  violation max and mean and the cost statistics
     */
    void SetSubProblemData(const std::vector<SubProblemDataMap>& subproblem_data_maps);

    /**
     * @brief Computes the norm of the row duals of each subproblem, after its last solve
     */
    void SetDuals(const SubproblemsMapPtr& subproblem_map);
    void SetMasterSolveTime(double master_solve_time);
    void UpdateAddedConstraints(int added_constraints);
    void BuildStateVector();

    /**
     * @brief RL reward of the current iteration:
     *
     *   r = alpha * (log(gap_prev) - log(gap)) + beta * (T_master / T_ref) - lambda
     *
     * The log-gap term is 0 on the first iteration (gap_prev is undefined).
     * Requires SetBoundaries() and SetMasterSolveTime() to have been called first.
     */
    [[nodiscard]] double ComputeReward() const;

    /**
     * @brief Serializes state_vector_ and subproblem_state_vectors_ to JSON, POSTs it to
     *  <url>/train and parses the server response, so the caller can read fields by name.
     *  On curl failure or parse error, returns an empty Json::Value and logs to stderr.
     *
     * JSON body shape:
     *   {
     *     "state_vector": [lb, ub, ...],
     *     "subproblem_state_vectors": { "<sub_id>": [violation, duals_norm2, cost, grad_norm2] },
     *     "reward": r,
     *     "instance_id": "<uuid>"
     *   }
     *
     * Python restore:
     *   data = json.loads(body)
     *   state = data["state_vector"]              # list[float]
     *   subs  = data["subproblem_state_vectors"]  # dict[str, list[float]]
     */
    [[nodiscard]] Json::Value Send() const;

private:
    /**
     * @brief POSTs body as JSON to <url><endpoint> and parses the response; empty on failure
     */
    [[nodiscard]] Json::Value Post(const std::string& endpoint, const Json::Value& body) const;

    std::string url_;
    std::string instance_id_;

    double lb_ = 0.0;
    double ub_ = 0.0;
    double delta_lb_ = 0.0;
    double delta_ub_ = 0.0;
    double gap_ = 0.0;
    double delta_gap_ = 0.0;
    double ro_ = 0.0;
    double ro_ub_ = 0.0;
    double ro_lb_ = 0.0;
    double prev_lb_ = 0.0;
    double prev_ub_ = 0.0;
    double prev_gap_ = 0.0;
    int added_constraints_previous_ = 0;
    int cumulative_added_constraints_ = 0;
    double master_solve_time_ = 0.0;

    // Reward hyperparameters
    double reward_alpha_ = 1.0;
    double reward_beta_ = 0.0;
    double reward_t_ref_ = 1.0;
    double reward_lambda_ = 0.0;
    bool first_iteration_ = true;
    std::map<std::string, double> violations_;
    std::map<std::string, double> duals_norm2_per_subproblem_;
    std::map<std::string, double> subproblem_costs_;
    std::map<std::string, double> subgradient_norm2_per_subproblem_;
    std::map<std::string, std::vector<double>> subproblem_state_vectors_;
    double violation_max_ = 0.0;
    double violation_mean_ = 0.0;
    double subproblem_cost_max_ = 0.0;
    double subproblem_cost_min_ = 0.0;
    double subproblem_cost_mean_ = 0.0;
    double subproblem_cost_std_ = 0.0;

    // Flat state vector: [lb, ub, delta_ub, delta_lb, gap, delta_gap, ro, ro_ub, ro_lb,
    //                     added_constraints_previous, cumulative_added_constraints,
    //                     master_solve_time, violation_max, violation_mean,
    //                     subproblem_cost_max, subproblem_cost_min,
    //                     subproblem_cost_mean, subproblem_cost_std]
    std::vector<double> state_vector_;
};
