Feature: Benders with micro-iterations

  # Port of the micro-iterations scenarios of antares-xpansion's
  # benders_memory_and_micro_iterations.feature. data_test/ieee96_micro_it is
  # data_test/ieee96_base with the security constraints taken out of the subproblems
  # (sub/) and put in constraints/: the plugin adds them back, so Benders must find the
  # optimum of ieee96_base.
  #
  # The plugin is the dummy one of the unit tests (tests/unit_tests/plugin): the build
  # copies it to plugin_inputs/. It replays the constraints that the real plugin returned
  # on this study, listed in sub_<s>_master_<it>_micro_<micro_it>.txt.
  @micro_iterations
  Scenario Outline: Benders with micro-iterations finds the optimum of ieee96_base, regardless of cache level and warm start
    Given the study path is "data_test/ieee96_micro_it"
    And the cache problems level is <cache_level>
    And the warm start is <warm_start>
    When I run benders with <procs> proc(s)
    Then the simulation succeeds
    And the problem_status is "OPTIMAL"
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
      | cache_level | warm_start | procs |
      | NO_CACHE    | 0          | 1     |
      | NO_CACHE    | 1          | 1     |
      | NO_CACHE    | 0          | 3     |
      | NO_CACHE    | 1          | 3     |
      | PER_SUB     | 0          | 1     |
      | PER_SUB     | 1          | 1     |
      | PER_SUB     | 0          | 3     |
      | PER_SUB     | 1          | 3     |
