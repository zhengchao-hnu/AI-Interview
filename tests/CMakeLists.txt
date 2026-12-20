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
