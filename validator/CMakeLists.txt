add_library(validator
    validator.cpp
)

target_include_directories(validator
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_features(validator PUBLIC cxx_std_17)
