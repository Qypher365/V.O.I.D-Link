#include "../src/emergency/emergency_manager.hpp"
#include <iostream>
#include <cassert>
#include <filesystem>

using namespace void_link::emergency;

void test_emergency_classification() {
    std::cout << "Testing emergency classification..." << std::endl;
    EmergencyManager mgr;
    mgr.initialize(""); // Initialize with empty KB

    std::string category;
    assert(mgr.is_emergency("help me i am bleeding", category));
    assert(category == "bleeding");

    assert(mgr.is_emergency("i am lost in the woods", category));
    assert(category == "lost_navigation");

    assert(!mgr.is_emergency("what is the weather like", category));
    std::cout << "  ✓ Passed" << std::endl;
}

int main() {
    test_emergency_classification();
    std::cout << "All emergency tests passed!" << std::endl;
    return 0;
}