#pragma once

#include "knowledge_base.hpp"
#include "safety_rules.hpp"
#include "retrieval.hpp"
#include <string>
#include <memory>
#include <functional>
#include <atomic>
#include <thread>
#include <filesystem>

namespace void_link::emergency {

class EmergencyManager {
public:
    using ResponseCallback = std::function<void(const EmergencyResponse&)>;

    EmergencyManager();
    ~EmergencyManager() = default;

    // Initialize with knowledge base path
    bool initialize(const std::string& kb_path);

    // Process user query (from STT)
    EmergencyResponse process_query(const std::string& query);

    // Process query asynchronously
    bool process_query_async(const std::string& query, ResponseCallback callback);

    // Check if query is emergency-related
    bool is_emergency(const std::string& query, std::string& category) const;

    // Get knowledge base for direct access
    const KnowledgeBase& get_knowledge_base() const { return knowledge_base_; }

    // Get safety rules
    const SafetyRules& get_safety_rules() const { return safety_rules_; }

    // Enable/disable emergency processing
    void set_enabled(bool enabled) { enabled_ = enabled; }
    bool is_enabled() const { return enabled_; }

private:
    KnowledgeBase knowledge_base_;
    SafetyRules safety_rules_;
    std::unique_ptr<RetrievalEngine> retrieval_engine_;
    std::atomic<bool> enabled_{true};
    std::atomic<bool> initialized_{false};
};

} // namespace void_link::emergency