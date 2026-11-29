Feature: Benders with micro-iterations

  # Port of the micro-iterations scenarios of antares-xpansion's
  # benders_memory_and_micro_iterations.feature, on ieee96_micro_it: the micro-iteration
  # version of e_2_e_study_cases/ieee96_10-25_65inc_67mon (ieee96, 8 subproblems sub_10 to
  # sub_17, 30 incidents, 40 monitored lines: minimal subproblems in sub/, security
  # constraints in constraints/, added by the plugin).
  #
  # The plugin library is not in the repository: put it at
  # e_2_e_study_cases/ieee96_micro_it/plugin_inputs/cpp_plugin.so (micro_iterations_config.json)
  # before running (it is git-ignored). Tagged @noci for that reason.
  #
  # Expected costs: the non micro-iteration study (ieee96_10-25_65inc_67mon) also finds 0, with
  # HiGHS on 3 processes, and the plugin adds no constraint on it.
  @micro_iterations @noci
  Scenario Outline: Benders with micro-iterations solves ieee96_micro_it, regardless of cache level and warm start
    Given the study path is "e_2_e_study_cases/ieee96_micro_it"
    And solver is "highs"
    And the cache problems level is <cache_level>
    And the warm start is <warm_start>
    When I run benders with <procs> proc(s)
    Then the simulation succeeds
    And the problem_status is "OPTIMAL"
    And the expected overall cost is 0
    And the expected investment cost is 0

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
