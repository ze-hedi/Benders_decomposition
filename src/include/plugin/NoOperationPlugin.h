#pragma once

#include "plugin/BendersPlugin.h"

class NoOperationPlugin final: public BendersPlugin
{
public:
    NoOperationPlugin();
    ~NoOperationPlugin() override = default;

    void OnBendersStart(const SubproblemsMapPtr& subproblem_map,
                        const BendersBaseOptions& options,
                        const std::filesystem::path& solver_log_file) override;

    void OnBendersEnd() override;

    void OnBendersIterationStart() override;
    void OnBendersIterationEnd() override;

    void OnBendersMasterResolutionEnd(std::map<std::string, double>& master_out,
                                      int& num_iter) override;
    void OnBendersMasterResolutionStart() override;

    void OnBendersSubResolutionStart(const SubproblemSolverPtr& sub_worker,
                                     std::string sub_name) override;
    void OnBendersSubResolutionEnd() override;

    void OnBendersMicroIterationStart() override;
    void OnBendersMicroIterationEnd(std::string sub_name,
                                    bool& added_rows,
                                    std::string solve_time,
                                    int num_master_iter,
                                    int num_micro_iter) override;

    bool ShouldRestoreSubproblemBasis() const override;
};
