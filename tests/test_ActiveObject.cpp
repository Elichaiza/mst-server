#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
#include "ActiveObject.hpp"
#include <future>
#include <vector>

TEST_CASE("ActiveObject runs its tasks one at a time, in order") {
    ActiveObject activeObject;
    std::vector<int> order;
    std::promise<void> done;

    for (int i = 0; i < 100; ++i) {
        activeObject.enqueue([&order, i] { order.push_back(i); });
    }
    activeObject.enqueue([&done] { done.set_value(); });

    REQUIRE(done.get_future().wait_for(std::chrono::seconds(5)) == std::future_status::ready);
    REQUIRE(order.size() == 100);
    for (int i = 0; i < 100; ++i) CHECK(order[i] == i);
}

TEST_CASE("ActiveObject can be stopped twice") {
    ActiveObject activeObject;
    activeObject.stop();
    activeObject.stop();
}

TEST_CASE("ActiveObject always starts its thread") {
    for (int i = 0; i < 200; ++i) {
        ActiveObject activeObject;
        std::promise<void> done;
        activeObject.enqueue([&done] { done.set_value(); });
        REQUIRE(done.get_future().wait_for(std::chrono::seconds(5)) == std::future_status::ready);
    }
}
