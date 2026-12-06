#include "safety_rules.hpp"
#include <algorithm>
#include <cctype>
#include <regex>

namespace void_link::emergency {

std::vector<std::string> SafetyRules::dangerous_patterns_ = {
    "take.*medication",
    "inject.*yourself",
    "cut.*open",
    "remove.*object",
    "give.*cpr.*if.*not.*trained",
    "move.*injured.*person",
    "straighten.*bone",
    "pop.*joint",
    "induce.*vomit",
    "drink.*bleach",
    "apply.*heat.*to.*bleeding"
};

void SafetyRules::load_defaults() {
    rules_.clear();

    // General medical disclaimer
    rules_.push_back({
        "general_disclaimer",
        "all",
        "any_medical_advice",
        "always_include_disclaimer",
        "This information is for educational purposes only and is not a substitute for professional medical advice. Seek professional help immediately for serious emergencies.",
        true
    });

    // Bleeding safety
    rules_.push_back({
        "bleeding_no_tourniquet_unless_trained",
        "bleeding",
        "severe_bleeding",
        "apply_direct_pressure_only",
        "Do not apply tourniquet unless you have proper training. Apply direct pressure with clean cloth.",
        true
    });

    rules_.push_back({
        "bleeding_no_remove_object",
        "bleeding",
        "embedded_object",
        "do_not_remove",
        "Do not remove embedded objects. Stabilize and seek help.",
        true
    });

    // Burns safety
    rules_.push_back({
        "burns_no_ice",
        "burns",
        "any_burn",
        "cool_with_water_not_ice",
        "Cool with running water (not ice) for 10-20 minutes. Do not apply ice, butter, or ointments.",
        true
    });

    rules_.push_back({
        "burns_no_break_blisters",
        "burns",
        "blisters_present",
        "do_not_break_blisters",
        "Do not break blisters. Cover with sterile non-stick dressing.",
        true
    });

    // Fractures safety
    rules_.push_back({
        "fracture_no_realign",
        "fractures",
        "suspected_fracture",
        "immobilize_only",
        "Do not attempt to realign bones. Immobilize in position found.",
        true
    });

    rules_.push_back({
        "fracture_check_circulation",
        "fractures",
        "after_immobilization",
        "check_circulation",
        "Check circulation (color, temperature, pulse) beyond injury site after immobilization.",
        true
    });

    // Environmental exposure
    rules_.push_back({
        "hypothermia_no_direct_heat",
        "environmental_exposure",
        "hypothermia",
        "gradual_warming",
        "Do not use direct heat (hot water, heating pads). Warm gradually with dry blankets and body heat.",
        true
    });

    rules_.push_back({
        "heatstroke_cool_rapidly",
        "environmental_exposure",
        "heatstroke",
        "rapid_cooling",
        "Cool rapidly with water immersion or wet cloths + fan. Do not give fluids if unconscious.",
        true
    });

    // Lost/navigation
    rules_.push_back({
        "lost_stay_put",
        "lost_navigation",
        "disoriented",
        "stay_put_signal",
        "Stay in one place to aid rescuers. Signal for help. Do not wander.",
        true
    });

    // Dehydration
    rules_.push_back({
        "dehydration_sip_slowly",
        "dehydration",
        "rehydrating",
        "sip_small_amounts",
        "Sip small amounts frequently. Do not drink large amounts rapidly.",
        true
    });

    // CPR/Unconscious
    rules_.push_back({
        "cpr_only_if_trained",
        "all",
        "unconscious_not_breathing",
        "hands_only_if_untrained",
        "If not trained in CPR, perform hands-only chest compressions (100-120/min) until help arrives.",
        true
    });

    // Allergic reaction
    rules_.push_back({
        "allergy_epinephrine_first",
        "all",
        "severe_allergic_reaction",
        "epinephrine_first",
        "Use epinephrine auto-injector immediately if available. Then seek emergency care.",
        true
    });
}

SafetyCheckResult SafetyRules::check_response(const std::string& category,
                                             const std::string& proposed_response,
                                             const std::string& user_query) const {
    SafetyCheckResult result;
    result.safe = true;

    std::string response_lower = proposed_response;
    std::transform(response_lower.begin(), response_lower.end(), response_lower.begin(), ::tolower);

    std::string query_lower = user_query;
    std::transform(query_lower.begin(), query_lower.end(), query_lower.begin(), ::tolower);

    // Check for dangerous patterns
    for (const auto& pattern : dangerous_patterns_) {
        try {
            std::regex re(pattern, std::regex_constants::icase);
            if (std::regex_search(response_lower, re)) {
                result.safe = false;
                result.warnings.push_back("Potentially dangerous instruction detected: " + pattern);
            }
        } catch (...) {
            // Regex error, skip
        }
    }

    // Check category-specific rules
    for (const auto& rule : rules_) {
        if (rule.category != "all" && rule.category != category) {
            continue;
        }

        // Simple keyword matching for condition
        std::string condition_lower = rule.condition;
        std::transform(condition_lower.begin(), condition_lower.end(), condition_lower.begin(), ::tolower);

        bool condition_matches = false;
        if (condition_lower == "any_medical_advice" ||
            condition_lower == "any_burn" ||
            condition_lower == "any" ||
            (query_lower.find(condition_lower) != std::string::npos) ||
            (response_lower.find(condition_lower) != std::string::npos)) {
            condition_matches = true;
        }

        if (condition_matches) {
            if (rule.mandatory) {
                result.mandatory_actions.push_back(rule.action);
                result.warnings.push_back(rule.warning);
            }
        }
    }

    // Always add disclaimer for medical categories
    if (category != "lost_navigation" && category != "all") {
        result.warnings.push_back(get_disclaimer(category));
    }

    return result;
}

std::string SafetyRules::get_disclaimer(const std::string& category) const {
    return "This guidance is for emergency situations only and does not replace professional medical care. "
           "Contact emergency services immediately for serious conditions.";
}

bool SafetyRules::contains_dangerous_content(const std::string& response) const {
    std::string response_lower = response;
    std::transform(response_lower.begin(), response_lower.end(), response_lower.begin(), ::tolower);

    for (const auto& pattern : dangerous_patterns_) {
        try {
            std::regex re(pattern, std::regex_constants::icase);
            if (std::regex_search(response_lower, re)) {
                return true;
            }
        } catch (...) {}
    }
    return false;
}

} // namespace void_link::emergency