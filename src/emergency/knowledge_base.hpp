#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <optional>
#include <filesystem>

namespace void_link::emergency {

struct EmergencyEntry {
    std::string id;
    std::string category;
    std::string title;
    std::string description;
    std::vector<std::string> steps;
    std::vector<std::string> warnings;
    std::vector<std::string> keywords;
    std::string source;
};

class KnowledgeBase {
public:
    explicit KnowledgeBase(const std::string& base_path = "");
    ~KnowledgeBase() = default;

    // Load knowledge base from directory
    bool load(const std::string& base_path);

    // Get entry by ID
    std::optional<EmergencyEntry> get_entry(const std::string& id) const;

    // Get all entries for a category
    std::vector<EmergencyEntry> get_category(const std::string& category) const;

    // Search entries by keywords
    std::vector<EmergencyEntry> search(const std::vector<std::string>& keywords, size_t max_results = 10) const;

    // Get all categories
    std::vector<std::string> get_categories() const;

    // Get all entry IDs
    std::vector<std::string> get_all_ids() const;

    // Get entry count
    size_t size() const { return entries_.size(); }

private:
    std::unordered_map<std::string, EmergencyEntry> entries_;
    std::unordered_map<std::string, std::vector<std::string>> category_index_;
    std::unordered_map<std::string, std::vector<std::string>> keyword_index_;
    std::string base_path_;

    bool load_category(const std::string& category, const std::filesystem::path& category_path);
    void build_indices();
};

} // namespace void_link::emergency