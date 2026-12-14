#include <cassert>
#include <iostream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "core/interview_session.h"

using interview::core::InterviewSession;

int main() {
    // 1. 编译期校验：Pimpl 封装与特殊成员函数语义
    static_assert(!std::is_copy_constructible_v<InterviewSession>, "InterviewSession should not be copy-constructible");
    static_assert(!std::is_copy_assignable_v<InterviewSession>, "InterviewSession should not be copy-assignable");
    static_assert(std::is_nothrow_move_constructible_v<InterviewSession>,
                  "InterviewSession should be nothrow move-constructible");
    static_assert(std::is_nothrow_move_assignable_v<InterviewSession>,
                  "InterviewSession should be nothrow move-assignable");
    static_assert(!std::is_convertible_v<std::string, InterviewSession>,
                  "InterviewSession constructor should be explicit");
    static_assert(sizeof(InterviewSession) == sizeof(void*), "Pimpl InterviewSession should only hold a unique_ptr");

    // 2. 运行期校验：默认构造与带参构造
    {
        InterviewSession default_session;
        InterviewSession named_session("Alice");
        assert(&default_session != &named_session);
    }

    // 3. 运行期校验：移动构造与移动赋值
    {
        InterviewSession s1("Bob");
        InterviewSession s2(std::move(s1));

        InterviewSession s3("Charlie");
        s3 = std::move(s2);
        assert(&s3 != &s1);
    }

    // 4. 运行期校验：放入容器并触发移动扩容
    {
        std::vector<InterviewSession> sessions;
        sessions.reserve(1);
        sessions.emplace_back("Candidate1");
        sessions.emplace_back("Candidate2");  // 触发扩容移动
        sessions.emplace_back("Candidate3");
        assert(sessions.size() == 3);
    }

    std::cout << "All InterviewSession assertions passed!" << std::endl;
    return 0;
}
