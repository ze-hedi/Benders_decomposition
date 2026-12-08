Feature: NB_CUTS_PER_ITER in options.json file sets the number cuts to add to the master problem at every iteration. We test that we converge to the right overall cost and with the correct solution

# Adapted from antares-xpansion benders_aggreg_cuts.feature. Rows with procs > 1
# run with ALGORITHM = MPI.

@short @full-launch
Scenario Outline: Benders converges to the same solution across cut aggregation and cache configurations
    Given the study path is "data_test/ieee96_base"
    And the cache problems level is <cache_level>
    And the number of cuts per iteration is <nb_cuts>
    When I run benders with <procs> proc(s)
    Then the simulation succeeds
    And the expected overall cost is 1.630789302019473
    And the expected investment cost is 1.6307893020221784
    And the solution is
      | variable          | value |
      | z[LINE-107-108_0] | 0.0   |
      | z[LINE-115-116_0] | 0.0   |
      | z[LINE-116-117_0] | 0.0   |
      | z[LINE-128-203_0] | 0.0   |
      | z[LINE-216-219_0] | 0.0   |
      | z[LINE-330-213]   | 0.0   |
      | z[LINE-330-319]   | 1.0   |

    Examples:
      | cache_level | nb_cuts    | procs |
      | NO_CACHE    | 0          | 1     |
      | NO_CACHE    | 5          | 1     |
      | PER_SUB     | 0          | 1     |
      | PER_SUB     | 5          | 1     |
      | NO_CACHE    | 0          | 3     |
      | NO_CACHE    | 5          | 3     |
      | PER_SUB     | 0          | 3     |
      | PER_SUB     | 5          | 3     |
