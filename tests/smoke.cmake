cmake_minimum_required(VERSION 3.16)

set(csv "${TEST_DIRECTORY}/results/smoke.csv")
set(benchmark_args --duration 0.03 --max-threads 2 --trials 2)

execute_process(
  COMMAND "${BENCHMARK_EXE}" ${benchmark_args} --csv "${csv}"
  RESULT_VARIABLE status
  OUTPUT_VARIABLE output
  ERROR_VARIABLE error
)
if(NOT status STREQUAL "0" OR NOT EXISTS "${csv}")
  message(FATAL_ERROR "Benchmark failed (${status}).\n${output}\n${error}")
endif()
if(NOT output MATCHES "median [0-9]+ ops/s")
  message(FATAL_ERROR "Median throughput is missing from the console output.\n${output}")
endif()

file(STRINGS "${csv}" rows)
list(LENGTH rows row_count)
if(NOT row_count EQUAL 17)
  message(FATAL_ERROR "Expected a CSV header and 16 trial rows, got ${row_count} lines.")
endif()
list(POP_FRONT rows header)
set(expected_header "workload,threads,seconds,operations,operations_per_second,checksum,working_set_bytes_per_thread,bytes_per_second,trial")
if(NOT header STREQUAL expected_header)
  message(FATAL_ERROR "Unexpected CSV header: ${header}")
endif()
foreach(workload Integer Floating Memory Prime)
  foreach(threads 1 2)
    foreach(trial 1 2)
      list(POP_FRONT rows row)
      if(workload STREQUAL "Memory")
        set(memory_columns "2097152,[^,]+")
      else()
        set(memory_columns ",")
      endif()
      if(NOT row MATCHES "^${workload},${threads},[^,]+,[0-9]+,[^,]+,[0-9]+,${memory_columns},${trial}$")
        message(FATAL_ERROR "Unexpected CSV row: ${row}")
      endif()
    endforeach()
  endforeach()
endforeach()

function(expect_failure diagnostic)
  execute_process(
    COMMAND "${BENCHMARK_EXE}" ${benchmark_args} --csv "${csv}" ${ARGN}
    RESULT_VARIABLE status
    OUTPUT_VARIABLE output
    ERROR_VARIABLE error
  )
  if(NOT status STREQUAL "1" OR NOT error MATCHES "${diagnostic}" OR output MATCHES "Benchmark complete")
    message(FATAL_ERROR "Expected ${diagnostic}, got status ${status}.\n${output}\n${error}")
  endif()
endfunction()

expect_failure("Invalid value for --duration" --duration nan)
expect_failure("Invalid value for --duration" --duration 0.03oops)
expect_failure("Invalid value for --max-threads" --max-threads 4294967297)
expect_failure("Invalid value for --trials" --trials 0)
expect_failure("Could not open CSV file" --csv "${TEST_DIRECTORY}")
expect_failure("Could not create CSV directory" --csv "${csv}/results.csv")
