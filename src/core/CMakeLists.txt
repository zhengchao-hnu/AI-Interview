add_library(ai_interview_core
    interview_session.cpp
    interview_orchestrator.cpp
    report_builder.cpp
)

target_include_directories(ai_interview_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(ai_interview_core
    PUBLIC
        cxx_std_17
)

if(MSVC)
    target_compile_options(ai_interview_core PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(ai_interview_core PRIVATE -Wall -Wextra -Wpedantic)
endif()
