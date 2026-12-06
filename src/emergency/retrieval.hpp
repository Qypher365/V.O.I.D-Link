#pragma once

#include <string>
#include <vector>
#include <optional>

namespace void_link::emergency {

struct EmergencyResponse {
    std::string guidance_text;
    std::string structured_alert;  // JSON for LoRa transmission
    std::vector<std::string> warnings;
    std::vector<std::string> mandatory_actions;
    bool requires_professional_help = true;
    std::string category;
    float confidence = 0.0f;
};

class RetrievalEngine {
public:
    RetrievalEngine(const KnowledgeBase& kb, const SafetyRules& safety);
    ~RetrievalEngine() = default;

    // Process user query and generate emergency response
    EmergencyResponse process_query(const std::string& query, const std::string& category = "") const;

    // Generate structured ALERT message for LoRa
    std::string generate_alert(const std::string& category,
                              const std::string& location = "",
                              const std::string& details = "") const;

    // Check if query is emergency-related
    bool is_emergency_query(const std::string& query, std::string& detected_category) const;

private:
    const KnowledgeBase& knowledge_base_;
    const SafetyRules& safety_rules_;

    // Emergency keywords for classification
    static const std::unordered_map<std::string, std::vector<std::string>> EMERGENCY_KEYWORDS;

    std::string build_guidance(const std::vector<EmergencyEntry>& entries,
                              const std::string& query) const;

    std::string format_steps(const std::vector<std::string>& steps) const;
};

} // namespace void_link::emergency