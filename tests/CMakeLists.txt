# Tests for CUDAAdvisor

# Basic functionality tests
add_executable(cuda_advisor_basic_test basic_test.cpp)
target_link_libraries(cuda_advisor_basic_test
    PRIVATE cuda_advisor::cuda_advisor
            LLVMCore
            LLVMSupport
)

# Memory access tests
add_executable(cuda_advisor_memory_test memory_test.cpp)
target_link_libraries(cuda_advisor_memory_test
    PRIVATE cuda_advisor::cuda_advisor
            LLVMCore
            LLVMSupport
)

# Call path tracking tests
add_executable(cuda_advisor_call_test call_test.cpp)
target_link_libraries(cuda_advisor_call_test
    PRIVATE cuda_advisor::cuda_advisor
            LLVMCore
            LLVMSupport
)

# Integration tests (require CUDA)
if(CUDA_FOUND)
    add_executable(cuda_advisor_integration_test integration_test.cu)
    target_link_libraries(cuda_advisor_integration_test
        PRIVATE cuda_advisor::cuda_advisor
                ${CUDA_LIBRARIES}
    )
    set_target_properties(cuda_advisor_integration_test PROPERTIES
        CUDA_SEPARABLE_COMPILATION ON
    )
endif()

# Performance benchmark
add_executable(cuda_advisor_benchmark benchmark.cpp)
target_link_libraries(cuda_advisor_benchmark
    PRIVATE cuda_advisor::cuda_advisor
            LLVMCore
            LLVMSupport
)

# Register tests with CTest
add_test(NAME basic_test COMMAND cuda_advisor_basic_test)
add_test(NAME memory_test COMMAND cuda_advisor_memory_test)
add_test(NAME call_test COMMAND cuda_advisor_call_test)
add_test(NAME benchmark COMMAND cuda_advisor_benchmark)

if(CUDA_FOUND)
    add_test(NAME integration_test COMMAND cuda_advisor_integration_test)
endif()

# Set test properties
set_tests_properties(
    basic_test memory_test call_test benchmark
    PROPERTIES
    TIMEOUT 60
    ENVIRONMENT "LLVM_DISABLE_SYMBOLIZATION=1"
)

# Test data directory
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/test_data)

# Copy test data if any
# file(COPY test_data DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
