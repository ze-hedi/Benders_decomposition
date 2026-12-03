#pragma once

#include <memory>
#include <string>

#include "benders_managers/BendersCutsManagerSequential.h"
#include "benders_managers/BendersSubProblemsManagerSequential.hxx"
#include "implementations/BendersBase.h"

/*!
 * \class BendersSequential
 * \brief Runs the Benders algorithm in a single process
 */
class BendersSequential: public BendersBase
{
public:
    BendersSequential(const BendersBaseOptions& options,
                      const CouplingMap& coupling_map,
                      Logger logger,
                      std::shared_ptr<Output::OutputWriter> writer,
                      std::shared_ptr<MathLoggerDriver> mathLoggerDriver);
    ~BendersSequential() override = default;

    void launch() override;
    virtual void BuildCut();
    void InitializeProblems() override;

    /**
     * @brief Reads the master and the subproblems from their MPS. InitializeProblems() then
     *  skips it
     */
    void ReadProblems();

    /**
     * @brief New run with these options and outputs, whose problems are clones of this one's
     *  if they are read (ReadProblems()), so that they are not read again
     */
    [[nodiscard]] std::unique_ptr<BendersSequential> clone(
      const BendersBaseOptions& options,
      Logger logger,
      std::shared_ptr<Output::OutputWriter> writer,
      std::shared_ptr<MathLoggerDriver> mathLoggerDriver) const;

    [[nodiscard]] std::string BendersName() const override
    {
        return "Sequential";
    }

protected:
    void free() override;
    void Run() override;

    std::unique_ptr<BendersSubProblemsManagerSequential> subproblems_manager_;

private:
    std::unique_ptr<BendersCutsManagerSequential> cuts_manager_;
    bool problems_read_ = false;

    void MakeSubproblemsManager();
};
