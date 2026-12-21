find_package(nlohmann_json CONFIG REQUIRED)

add_library(ai_interview_report
    json_report_writer.cpp
)

target_include_directories(ai_interview_report
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(ai_interview_report
    PUBLIC
        ai_interview_core
    PRIVATE
        nlohmann_json::nlohmann_json
)

target_compile_features(ai_interview_report
    PUBLIC
        cxx_std_17
)

if(MSVC)
    target_compile_options(ai_interview_report PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(ai_interview_report PRIVATE -Wall -Wextra -Wpedantic)
endif()
