add_executable(validator_test
    main.cpp
)

target_link_libraries(validator_test
    PRIVATE
        validator
)
