add_executable(test_interview_session
    test_interview_session.cpp
)

target_link_libraries(test_interview_session
    PRIVATE
        ai_interview_core
)

add_test(NAME test_interview_session COMMAND test_interview_session)

add_executable(test_llm_module
    test_llm_module.cpp
)

target_link_libraries(test_llm_module
    PRIVATE
        ai_interview_llm
)

if(MSVC)
    target_compile_options(test_llm_module PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(test_llm_module PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME test_llm_module COMMAND test_llm_module)

find_package(nlohmann_json CONFIG REQUIRED)

add_executable(test_report_module
    test_report_module.cpp
)

target_link_libraries(test_report_module
    PRIVATE
        ai_interview_core
        ai_interview_report
        nlohmann_json::nlohmann_json
)

if(MSVC)
    target_compile_options(test_report_module PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(test_report_module PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME test_report_module COMMAND test_report_module)

add_executable(test_pdf_module
    test_pdf_module.cpp
)

target_link_libraries(test_pdf_module
    PRIVATE
        ai_interview_core
        ai_interview_pdf
)

if(MSVC)
    target_compile_options(test_pdf_module PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(test_pdf_module PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME test_pdf_module COMMAND test_pdf_module)

add_executable(test_config_module
    test_config_module.cpp
    ${PROJECT_SOURCE_DIR}/src/app/cli_app.cpp
)

target_include_directories(test_config_module
    PRIVATE
        ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(test_config_module
    PRIVATE
        ai_interview_config
        ai_interview_core
        ai_interview_pdf
        ai_interview_llm
        ai_interview_report
)

if(MSVC)
    target_compile_options(test_config_module PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(test_config_module PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME test_config_module COMMAND test_config_module)
