add_executable(validator_app
    main.cpp
)

target_link_libraries(validator_app
    PRIVATE
        validator
)
