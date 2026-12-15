add_executable(test_interview_session
    test_interview_session.cpp
)

target_link_libraries(test_interview_session
    PRIVATE
        ai_interview_core
)

add_test(NAME test_interview_session COMMAND test_interview_session)
