#include "utilities/rl/BendersIterationDataSender.h"

#include <curl/curl.h>
#include <json/reader.h>
#include <json/writer.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <numeric>
BendersIterationDataSender::BendersIterationDataSender(std::string url): url_(std::move(url))
{
    if (!url_.empty() && url_.back() == '/')
    {
        url_.pop_back();
    }
}

void BendersIterationDataSender::SetInstanceId(std::string instance_id)
{
    instance_id_ = std::move(instance_id);
}

const std::string& BendersIterationDataSender::InstanceId() const
{
    return instance_id_;
}

Json::Value BendersIterationDataSender::SetInstance() const
{
    Json::Value body(Json::objectValue);
    body["instance_id"] = instance_id_;
    return Post("/set_instances", body);
}

Json::Value BendersIterationDataSender::SendEnd() const
{
    Json::Value body(Json::objectValue);
    body["instance_id"] = instance_id_;
    body["end"] = true;
    return Post("/end", body);
}

void BendersIterationDataSender::SetBoundaries(double lb, double ub, int num_it)
{
    lb_ = lb;
    ub_ = ub;
    delta_ub_ = (num_it == 1) ? 0.0 : (ub - prev_ub_);
    delta_lb_ = (num_it == 1) ? 0.0 : (prev_lb_ - lb);
    gap_ = (ub - lb) / (std::abs(ub) + 1e-6);
    delta_gap_ = (num_it == 1) ? 0.0 : (prev_gap_ - gap_);
    ro_ = delta_gap_ / (std::abs(gap_) + 1e-6);
    ro_ub_ = delta_ub_ / (std::abs(ub_) + 1e-6);
    ro_lb_ = delta_lb_ / (std::abs(lb_) + 1e-6);
    prev_lb_ = lb_;
    prev_ub_ = ub_;
    prev_gap_ = gap_;
    first_iteration_ = (num_it == 1);
}

void BendersIterationDataSender::UpdateAddedConstraints(int added_constraints)
{
    added_constraints_previous_ = added_constraints;
    cumulative_added_constraints_ += added_constraints;
}

void BendersIterationDataSender::SetDuals(const SubproblemsMapPtr& subproblem_map)
{
    duals_norm2_per_subproblem_.clear();
    for (const auto& [name, subproblem]: subproblem_map)
    {
        if (!subproblem)
        {
            continue;
        }
        const std::vector<double> duals = subproblem->get_duals();
        const double norm2 = std::sqrt(
          std::inner_product(duals.begin(), duals.end(), duals.begin(), 0.0));
        duals_norm2_per_subproblem_[name] = norm2;
    }
}

void BendersIterationDataSender::SetMasterSolveTime(double master_solve_time)
{
    master_solve_time_ = master_solve_time;
}

void BendersIterationDataSender::SetSubProblemData(
  const std::vector<SubProblemDataMap>& subproblem_data_maps)
{
    violations_.clear();
    subproblem_costs_.clear();
    subgradient_norm2_per_subproblem_.clear();

    for (const auto& subproblem_map: subproblem_data_maps)
    {
        for (const auto& [name, data]: subproblem_map)
        {
            violations_[name] = data.subproblem_cost - data.single_subpb_costs_under_approx;
            subproblem_costs_[name] = data.subproblem_cost;
            const double norm2 = std::sqrt(
              std::accumulate(data.var_name_and_subgradient.begin(),
                              data.var_name_and_subgradient.end(),
                              0.0,
                              [](double acc, const auto& kv)
                              { return acc + kv.second * kv.second; }));
            subgradient_norm2_per_subproblem_[name] = norm2;
        }
    }

    if (violations_.empty())
    {
        violation_max_ = 0.0;
        violation_mean_ = 0.0;
        subproblem_cost_max_ = 0.0;
        subproblem_cost_min_ = 0.0;
        subproblem_cost_mean_ = 0.0;
        subproblem_cost_std_ = 0.0;
        return;
    }

    violation_max_ = std::max_element(violations_.begin(),
                                      violations_.end(),
                                      [](const auto& a, const auto& b)
                                      { return a.second < b.second; })
                       ->second;

    violation_mean_ = std::accumulate(violations_.begin(),
                                      violations_.end(),
                                      0.0,
                                      [](double sum, const auto& kv) { return sum + kv.second; })
                      / violations_.size();

    // --- subproblem_cost statistics ---
    std::vector<double> costs;
    costs.reserve(violations_.size());
    for (const auto& subproblem_map: subproblem_data_maps)
    {
        for (const auto& [name, data]: subproblem_map)
        {
            costs.push_back(data.subproblem_cost);
        }
    }

    subproblem_cost_max_ = *std::max_element(costs.begin(), costs.end());
    subproblem_cost_min_ = *std::min_element(costs.begin(), costs.end());
    subproblem_cost_mean_ = std::accumulate(costs.begin(), costs.end(), 0.0) / costs.size();

    const double variance = std::accumulate(costs.begin(),
                                            costs.end(),
                                            0.0,
                                            [mean = subproblem_cost_mean_](double acc, double c)
                                            { return acc + (c - mean) * (c - mean); })
                            / costs.size();
    subproblem_cost_std_ = std::sqrt(variance);
}

void BendersIterationDataSender::BuildStateVector()
{
    subproblem_state_vectors_.clear();
    for (const auto& [name, cost]: subproblem_costs_)
    {
        subproblem_state_vectors_[name] = {
          violations_.count(name) ? violations_.at(name) : 0.0,
          duals_norm2_per_subproblem_.count(name) ? duals_norm2_per_subproblem_.at(name) : 0.0,
          cost,
          subgradient_norm2_per_subproblem_.count(name)
            ? subgradient_norm2_per_subproblem_.at(name)
            : 0.0};
    }

    state_vector_ = {lb_,
                     ub_,
                     delta_ub_,
                     delta_lb_,
                     gap_,
                     delta_gap_,
                     ro_,
                     ro_ub_,
                     ro_lb_,
                     static_cast<double>(added_constraints_previous_),
                     static_cast<double>(cumulative_added_constraints_),
                     master_solve_time_,
                     violation_max_,
                     violation_mean_,
                     subproblem_cost_max_,
                     subproblem_cost_min_,
                     subproblem_cost_mean_,
                     subproblem_cost_std_};
}

double BendersIterationDataSender::ComputeReward() const
{
    double log_gap_term = 0.0;
    if (!first_iteration_ && prev_gap_ > 0.0 && gap_ > 0.0)
    {
        log_gap_term = reward_alpha_ * (std::log(prev_gap_) - std::log(gap_));
    }
    const double master_time_term = reward_beta_ * (master_solve_time_ / reward_t_ref_);
    return log_gap_term + master_time_term - reward_lambda_;
}

Json::Value BendersIterationDataSender::Send() const
{
    // --- Build JSON body ---
    Json::Value root(Json::objectValue);

    Json::Value sv(Json::arrayValue);
    for (double v: state_vector_)
    {
        sv.append(v);
    }
    root["state_vector"] = std::move(sv);

    Json::Value subs(Json::objectValue);
    for (const auto& [name, vec]: subproblem_state_vectors_)
    {
        Json::Value sub_sv(Json::arrayValue);
        for (double v: vec)
        {
            sub_sv.append(v);
        }
        subs[name] = std::move(sub_sv);
    }
    root["subproblem_state_vectors"] = std::move(subs);
    root["reward"] = ComputeReward();
    root["instance_id"] = instance_id_;

    return Post("/train", root);
}

Json::Value BendersIterationDataSender::Post(const std::string& endpoint,
                                             const Json::Value& root) const
{
    const std::string url = url_ + endpoint;
    // DECISION: StreamWriterBuilder/CharReaderBuilder instead of xpansion's FastWriter/Reader,
    // deprecated in jsoncpp 1.9
    Json::StreamWriterBuilder writer_builder;
    writer_builder["indentation"] = "";
    const std::string body = Json::writeString(writer_builder, root);

    // --- POST via libcurl ---
    CURL* curl = curl_easy_init();
    if (!curl)
    {
        std::cerr << "[BendersIterationDataSender] curl_easy_init() failed\n";
        return {};
    }

    std::string response_body;

    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(body.size()));
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    // Fail fast: don't block the solver for more than 2 seconds
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 2L);
    // Capture response body into response_body
    curl_easy_setopt(curl,
                     CURLOPT_WRITEFUNCTION,
                     +[](char* ptr, size_t size, size_t nmemb, void* userdata) -> size_t
                     {
                         static_cast<std::string*>(userdata)->append(ptr, size * nmemb);
                         return size * nmemb;
                     });
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response_body);

    const CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK)
    {
        std::cerr << "[BendersIterationDataSender] POST failed: " << curl_easy_strerror(res)
                  << "\n";
        return {};
    }

    // --- Parse JSON response ---
    Json::Value response;
    std::string errors;
    const std::unique_ptr<Json::CharReader> reader(Json::CharReaderBuilder().newCharReader());
    if (!reader->parse(response_body.data(),
                       response_body.data() + response_body.size(),
                       &response,
                       &errors))
    {
        std::cerr << "[BendersIterationDataSender] Failed to parse server response: " << errors
                  << "\n";
        return {};
    }

    return response;
}
