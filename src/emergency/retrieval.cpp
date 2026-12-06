#include "retrieval.hpp"
#include <sstream>
#include <algorithm>
#include <cctype>
#include <unordered_map>

namespace void_link::emergency {

const std::unordered_map<std::string, std::vector<std::string>> RetrievalEngine::EMERGENCY_KEYWORDS = {
    {"bleeding", {"bleeding", "blood", "hemorrhage", "cut", "wound", "gash", "laceration", "artery", "vein"}},
    {"burns", {"burn", "burned", "scald", "fire", "heat", "thermal", "chemical burn", "electrical burn"}},
    {"fractures", {"fracture", "broken bone", "break", "crack", "bone", "skeleton", "compound fracture"}},
    {"physical_injuries", {"injury", "hurt", "pain", "trauma", "bruise", "sprain", "strain", "concussion", "head injury"}},
    {"lost_navigation", {"lost", "disoriented", "where am i", "can't find", "direction", "navigation", "map"}},
    {"dehydration", {"dehydration", "thirsty", "no water", "dry", "heat exhaustion", "electrolyte"}},
    {"environmental_exposure", {"hypothermia", "heatstroke", "frostbite", "cold", "hot", "exposure", "weather", "altitude"}}
};

RetrievalEngine::RetrievalEngine(const KnowledgeBase& kb, const SafetyRules& safety)
    : knowledge_base_(kb), safety_rules_(safety) {}

EmergencyResponse RetrievalEngine::process_query(const std::string& query, const std::string& category) const {
    EmergencyResponse response;
    std::string detected_category = category;

    // If no category provided, try to detect
    if (detected_category.empty()) {
        is_emergency_query(query, detected_category);
    }

    response.category = detected_category;

    // Search knowledge base
    std::vector<std::string> keywords;
    std::string word;
    for (char c : query) {
        if (std::isalnum(c)) {
            word += std::tolower(c);
        } else if (!word.empty()) {
            if (word.length() > 2) {
                keywords.push_back(word);
            }
            word.clear();
        }
    }
    if (!word.empty() && word.length() > 2) {
        keywords.push_back(word);
    }

    auto entries = knowledge_base_.search(keywords, 5);

    if (!entries.empty()) {
        response.guidance_text = build_guidance(entries, query);
        response.confidence = 0.8f;
    } else {
        // Fallback to category-based retrieval
        auto cat_entries = knowledge_base_.get_category(detected_category);
        if (!cat_entries.empty()) {
            response.guidance_text = build_guidance(cat_entries, query);
            response.confidence = 0.5f;
        } else {
            response.guidance_text = "I don't have specific guidance for this emergency. Please contact emergency services immediately.";
            response.confidence = 0.1f;
        }
    }

    // Apply safety rules
    auto safety_result = safety_rules_.check_response(detected_category, response.guidance_text, query);
    response.warnings = safety_result.warnings;
    response.mandatory_actions = safety_result.mandatory_actions;

    // Generate structured alert
    response.structured_alert = generate_alert(detected_category, "", query);

    // Always recommend professional help for medical emergencies
    if (detected_category != "lost_navigation") {
        response.requires_professional_help = true;
    }

    return response;
}

std::string RetrievalEngine::generate_alert(const std::string& category,
                                           const std::string& location,
                                           const std::string& details) const {
    // Create JSON alert message
    std::ostringstream json;
    json << "{";
    json << "\"type\":\"ALERT\",";
    json << "\"category\":\"" << category << "\",";
    json << "\"timestamp\":" << std::time(nullptr) << ",";
    json << "\"details\":\"" << details << "\"";
    if (!location.empty()) {
        json << ",\"location\":\"" << location << "\"";
    }
    json << "}";
    return json.str();
}

bool RetrievalEngine::is_emergency_query(const std::string& query, std::string& detected_category) const {
    std::string query_lower = query;
    std::transform(query_lower.begin(), query_lower.end(), query_lower.begin(), ::tolower);

    // Check for explicit emergency keywords
    std::vector<std::string> emergency_triggers = {
        "emergency", "help", "urgent", "sos", "mayday", "danger",
        "dying", "unconscious", "not breathing", "can't breathe"
    };

    for (const auto& trigger : emergency_triggers) {
        if (query_lower.find(trigger) != std::string::npos) {
            detected_category = "general";
            return true;
        }
    }

    // Check category-specific keywords
    int max_matches = 0;
    for (const auto& [category, keywords] : EMERGENCY_KEYWORDS) {
        int matches = 0;
        for (const auto& keyword : keywords) {
            if (query_lower.find(keyword) != std::string::npos) {
                matches++;
            }
        }
        if (matches > max_matches) {
            max_matches = matches;
            detected_category = category;
        }
    }

    return max_matches > 0;
}

std::string RetrievalEngine::build_guidance(const std::vector<EmergencyEntry>& entries,
                                           const std::string& /*query*/) const {
    if (entries.empty()) {
        return "No specific guidance available. Contact emergency services.";
    }

    std::ostringstream guidance;

    // Use the best matching entry
    const auto& best = entries[0];

    guidance << best.title << ". ";

    if (!best.description.empty()) {
        guidance << best.description << " ";
    }

    if (!best.steps.empty()) {
        guidance << "Steps: " << format_steps(best.steps) << " ";
    }

    if (!best.warnings.empty()) {
        guidance << "Warnings: ";
        for (size_t i = 0; i < best.warnings.size(); ++i) {
            if (i > 0) guidance << "; ";
            guidance << best.warnings[i];
        }
        guidance << " ";
    }

    // Add disclaimer
    guidance << safety_rules_.get_disclaimer(best.category);

    return guidance.str();
}

std::string RetrievalEngine::format_steps(const std::vector<std::string>& steps) const {
    std::ostringstream formatted;
    for (size_t i = 0; i < steps.size(); ++i) {
        if (i > 0) formatted << ". ";
        formatted << (i + 1) << ". " << steps[i];
    }
    return formatted.str();
}

} // namespace void_link::emergency