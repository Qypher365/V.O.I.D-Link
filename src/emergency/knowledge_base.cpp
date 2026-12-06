#include "knowledge_base.hpp"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

namespace void_link::emergency {

KnowledgeBase::KnowledgeBase(const std::string& base_path) : base_path_(base_path) {
    if (!base_path.empty()) {
        load(base_path);
    }
}

bool KnowledgeBase::load(const std::string& base_path) {
    base_path_ = base_path;
    entries_.clear();
    category_index_.clear();
    keyword_index_.clear();

    std::filesystem::path kb_path(base_path);
    if (!std::filesystem::exists(kb_path)) {
        return false;
    }

    for (const auto& entry : std::filesystem::directory_iterator(kb_path)) {
        if (entry.is_directory()) {
            load_category(entry.path().filename().string(), entry.path());
        }
    }

    build_indices();
    return !entries_.empty();
}

bool KnowledgeBase::load_category(const std::string& category, const std::filesystem::path& category_path) {
    for (const auto& entry : std::filesystem::directory_iterator(category_path)) {
        if (entry.path().extension() == ".json") {
            std::ifstream file(entry.path());
            if (!file.is_open()) continue;

            std::stringstream buffer;
            buffer << file.rdbuf();
            std::string json_str = buffer.str();

            // Simple JSON parsing for our format
            EmergencyEntry e;
            e.category = category;

            // Parse ID
            size_t id_pos = json_str.find("\"id\"");
            if (id_pos != std::string::npos) {
                id_pos = json_str.find(':', id_pos);
                id_pos = json_str.find('"', id_pos);
                size_t id_end = json_str.find('"', id_pos + 1);
                e.id = json_str.substr(id_pos + 1, id_end - id_pos - 1);
            }

            // Parse title
            size_t title_pos = json_str.find("\"title\"");
            if (title_pos != std::string::npos) {
                title_pos = json_str.find(':', title_pos);
                title_pos = json_str.find('"', title_pos);
                size_t title_end = json_str.find('"', title_pos + 1);
                e.title = json_str.substr(title_pos + 1, title_end - title_pos - 1);
            }

            // Parse description
            size_t desc_pos = json_str.find("\"description\"");
            if (desc_pos != std::string::npos) {
                desc_pos = json_str.find(':', desc_pos);
                desc_pos = json_str.find('"', desc_pos);
                size_t desc_end = json_str.find('"', desc_pos + 1);
                e.description = json_str.substr(desc_pos + 1, desc_end - desc_pos - 1);
            }

            // Parse steps array
            size_t steps_pos = json_str.find("\"steps\"");
            if (steps_pos != std::string::npos) {
                steps_pos = json_str.find('[', steps_pos);
                size_t steps_end = json_str.find(']', steps_pos);
                std::string steps_str = json_str.substr(steps_pos + 1, steps_end - steps_pos - 1);
                // Simple parsing of string array
                size_t start = 0;
                while (true) {
                    start = steps_str.find('"', start);
                    if (start == std::string::npos) break;
                    size_t end = steps_str.find('"', start + 1);
                    if (end == std::string::npos) break;
                    e.steps.push_back(steps_str.substr(start + 1, end - start - 1));
                    start = end + 1;
                }
            }

            // Parse warnings array
            size_t warn_pos = json_str.find("\"warnings\"");
            if (warn_pos != std::string::npos) {
                warn_pos = json_str.find('[', warn_pos);
                size_t warn_end = json_str.find(']', warn_pos);
                std::string warn_str = json_str.substr(warn_pos + 1, warn_end - warn_pos - 1);
                size_t start = 0;
                while (true) {
                    start = warn_str.find('"', start);
                    if (start == std::string::npos) break;
                    size_t end = warn_str.find('"', start + 1);
                    if (end == std::string::npos) break;
                    e.warnings.push_back(warn_str.substr(start + 1, end - start - 1));
                    start = end + 1;
                }
            }

            // Parse keywords array
            size_t kw_pos = json_str.find("\"keywords\"");
            if (kw_pos != std::string::npos) {
                kw_pos = json_str.find('[', kw_pos);
                size_t kw_end = json_str.find(']', kw_pos);
                std::string kw_str = json_str.substr(kw_pos + 1, kw_end - kw_pos - 1);
                size_t start = 0;
                while (true) {
                    start = kw_str.find('"', start);
                    if (start == std::string::npos) break;
                    size_t end = kw_str.find('"', start + 1);
                    if (end == std::string::npos) break;
                    e.keywords.push_back(kw_str.substr(start + 1, end - start - 1));
                    start = end + 1;
                }
            }

            // Parse source
            size_t src_pos = json_str.find("\"source\"");
            if (src_pos != std::string::npos) {
                src_pos = json_str.find(':', src_pos);
                src_pos = json_str.find('"', src_pos);
                size_t src_end = json_str.find('"', src_pos + 1);
                e.source = json_str.substr(src_pos + 1, src_end - src_pos - 1);
            }

            if (!e.id.empty()) {
                entries_[e.id] = std::move(e);
            }
        }
    }

    return true;
}

void KnowledgeBase::build_indices() {
    for (const auto& [id, entry] : entries_) {
        // Category index
        category_index_[entry.category].push_back(id);

        // Keyword index
        for (const auto& keyword : entry.keywords) {
            std::string kw_lower = keyword;
            std::transform(kw_lower.begin(), kw_lower.end(), kw_lower.begin(), ::tolower);
            keyword_index_[kw_lower].push_back(id);
        }

        // Also index words from title and description
        auto index_words = [&](const std::string& text) {
            std::string word;
            for (char c : text) {
                if (std::isalnum(c)) {
                    word += std::tolower(c);
                } else if (!word.empty()) {
                    if (word.length() > 3) {
                        keyword_index_[word].push_back(id);
                    }
                    word.clear();
                }
            }
            if (!word.empty() && word.length() > 3) {
                keyword_index_[word].push_back(id);
            }
        };

        index_words(entry.title);
        index_words(entry.description);
        for (const auto& step : entry.steps) {
            index_words(step);
        }
    }
}

std::optional<EmergencyEntry> KnowledgeBase::get_entry(const std::string& id) const {
    auto it = entries_.find(id);
    if (it != entries_.end()) {
        return it->second;
    }
    return std::nullopt;
}

std::vector<EmergencyEntry> KnowledgeBase::get_category(const std::string& category) const {
    std::vector<EmergencyEntry> result;
    auto it = category_index_.find(category);
    if (it != category_index_.end()) {
        for (const auto& id : it->second) {
            auto entry_it = entries_.find(id);
            if (entry_it != entries_.end()) {
                result.push_back(entry_it->second);
            }
        }
    }
    return result;
}

std::vector<EmergencyEntry> KnowledgeBase::search(const std::vector<std::string>& keywords, size_t max_results) const {
    std::unordered_map<std::string, int> scores;

    for (const auto& keyword : keywords) {
        std::string kw_lower = keyword;
        std::transform(kw_lower.begin(), kw_lower.end(), kw_lower.begin(), ::tolower);

        // Exact keyword match
        auto it = keyword_index_.find(kw_lower);
        if (it != keyword_index_.end()) {
            for (const auto& id : it->second) {
                scores[id] += 10;
            }
        }

        // Partial matches
        for (const auto& [index_kw, ids] : keyword_index_) {
            if (index_kw.find(kw_lower) != std::string::npos || kw_lower.find(index_kw) != std::string::npos) {
                for (const auto& id : ids) {
                    scores[id] += 5;
                }
            }
        }
    }

    // Sort by score
    std::vector<std::pair<std::string, int>> sorted_scores(scores.begin(), scores.end());
    std::sort(sorted_scores.begin(), sorted_scores.end(),
              [](const auto& a, const auto& b) { return a.second > b.second; });

    std::vector<EmergencyEntry> result;
    for (const auto& [id, score] : sorted_scores) {
        if (result.size() >= max_results) break;
        auto it = entries_.find(id);
        if (it != entries_.end()) {
            result.push_back(it->second);
        }
    }

    return result;
}

std::vector<std::string> KnowledgeBase::get_categories() const {
    std::vector<std::string> cats;
    cats.reserve(category_index_.size());
    for (const auto& [cat, _] : category_index_) {
        cats.push_back(cat);
    }
    return cats;
}

std::vector<std::string> KnowledgeBase::get_all_ids() const {
    std::vector<std::string> ids;
    ids.reserve(entries_.size());
    for (const auto& [id, _] : entries_) {
        ids.push_back(id);
    }
    return ids;
}

} // namespace void_link::emergency