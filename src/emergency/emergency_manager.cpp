#include "emergency_manager.hpp"

namespace void_link::emergency {

EmergencyManager::EmergencyManager() {
    safety_rules_.load_defaults();
}

bool EmergencyManager::initialize(const std::string& kb_path) {
    if (initialized_.load()) {
        return true;
    }

    if (!knowledge_base_.load(kb_path)) {
        // Try to create sample knowledge base if it doesn't exist
        if (!kb_path.empty()) {
            std::filesystem::create_directories(kb_path);
        }
    }

    retrieval_engine_ = std::make_unique<RetrievalEngine>(knowledge_base_, safety_rules_);
    initialized_ = true;
    return true;
}

EmergencyResponse EmergencyManager::process_query(const std::string& query) {
    if (!enabled_.load() || !initialized_.load()) {
        EmergencyResponse response;
        response.guidance_text = "Emergency system not initialized.";
        response.confidence = 0.0f;
        return response;
    }

    return retrieval_engine_->process_query(query);
}

bool EmergencyManager::process_query_async(const std::string& query, ResponseCallback callback) {
    if (!enabled_.load() || !initialized_.load() || !callback) {
        return false;
    }

    std::thread([this, query, callback]() {
        auto response = process_query(query);
        callback(response);
    }).detach();

    return true;
}

bool EmergencyManager::is_emergency(const std::string& query, std::string& category) const {
    if (!enabled_.load() || !initialized_.load()) {
        return false;
    }

    return retrieval_engine_->is_emergency_query(query, category);
}

} // namespace void_link::emergency