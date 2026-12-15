add_executable(ai_interview_cli
    main.cpp
)

target_link_libraries(ai_interview_cli
    PRIVATE
        ai_interview_core
)

target_compile_features(ai_interview_cli
    PRIVATE
        cxx_std_17
)

if(MSVC)
    target_compile_options(ai_interview_cli PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(ai_interview_cli PRIVATE -Wall -Wextra -Wpedantic)
endif()
