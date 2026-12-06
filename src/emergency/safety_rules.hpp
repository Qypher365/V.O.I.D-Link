#pragma once

#include <string>
#include <vector>
#include <optional>

namespace void_link::emergency {

struct SafetyRule {
    std::string id;
    std::string category;
    std::string condition;  // When this rule applies
    std::string action;     // What to do
    std::string warning;    // Warning message
    bool mandatory = true;  // If true, must be followed
};

struct SafetyCheckResult {
    bool safe = true;
    std::vector<std::string> warnings;
    std::vector<std::string> mandatory_actions;
    std::string override_message;  // If not safe and cannot proceed
};

class SafetyRules {
public:
    SafetyRules() = default;
    ~SafetyRules() = default;

    // Load default safety rules
    void load_defaults();

    // Check if a proposed action/response is safe
    SafetyCheckResult check_response(const std::string& category,
                                    const std::string& proposed_response,
                                    const std::string& user_query) const;

    // Get mandatory disclaimer for a category
    std::string get_disclaimer(const std::string& category) const;

    // Check if response contains dangerous content
    bool contains_dangerous_content(const std::string& response) const;

private:
    std::vector<SafetyRule> rules_;

    static std::vector<std::string> dangerous_patterns_;
};

} // namespace void_link::emergency