#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest.h>
#include <taskflow/taskflow.hpp>

TEST_CASE("TaskQuery.Basic" * doctest::timeout(300)) {

  tf::Taskflow taskflow;

  auto t1 = taskflow.emplace([](){}).name("task1");
  auto t2 = taskflow.emplace([](){}).name("task2");
  auto t3 = taskflow.emplace([](){}).name("task3");

  REQUIRE(taskflow.has_task("task1") == true);
  REQUIRE(taskflow.has_task("task2") == true);
  REQUIRE(taskflow.has_task("task3") == true);
  REQUIRE(taskflow.has_task("task4") == false);

  auto found1 = taskflow.find_task("task1");
  REQUIRE(found1.has_value() == true);
  REQUIRE(*found1 == t1);

  auto found2 = taskflow.find_task("task2");
  REQUIRE(found2.has_value() == true);
  REQUIRE(*found2 == t2);

  auto not_found = taskflow.find_task("non_existent");
  REQUIRE(not_found.has_value() == false);
}

TEST_CASE("TaskQuery.EmptyString" * doctest::timeout(300)) {

  tf::Taskflow taskflow;

  auto unnamed = taskflow.emplace([](){});
  REQUIRE(unnamed.name().empty());

  REQUIRE(taskflow.has_task("") == true);

  auto found = taskflow.find_task("");
  REQUIRE(found.has_value() == true);
  REQUIRE(*found == unnamed);

  auto named = taskflow.emplace([](){}).name("some_name");
  REQUIRE(taskflow.has_task("") == true);
  REQUIRE(taskflow.has_task("some_name") == true);
}

TEST_CASE("TaskQuery.MultipleSameName" * doctest::timeout(300)) {

  tf::Taskflow taskflow;

  auto first = taskflow.emplace([](){}).name("same_name");
  auto second = taskflow.emplace([](){}).name("same_name");
  auto third = taskflow.emplace([](){}).name("same_name");

  REQUIRE(taskflow.has_task("same_name") == true);

  auto found = taskflow.find_task("same_name");
  REQUIRE(found.has_value() == true);
  REQUIRE(*found == first);
  REQUIRE(*found != second);
  REQUIRE(*found != third);
}

TEST_CASE("TaskQuery.NoSubflowRecursion" * doctest::timeout(300)) {

  tf::Taskflow taskflow;

  auto parent = taskflow.emplace([](tf::Subflow& sf) {
    sf.emplace([](){}).name("child_task");
    auto inner = sf.emplace([](){}).name("inner");
    sf.emplace([inner](tf::Subflow& ssf) {
      ssf.emplace([](){}).name("grandchild");
    }).name("nested_parent");
  }).name("parent");

  REQUIRE(taskflow.has_task("parent") == true);
  REQUIRE(taskflow.has_task("child_task") == false);
  REQUIRE(taskflow.has_task("inner") == false);
  REQUIRE(taskflow.has_task("grandchild") == false);
  REQUIRE(taskflow.has_task("nested_parent") == false);

  auto found_parent = taskflow.find_task("parent");
  REQUIRE(found_parent.has_value() == true);
  REQUIRE(*found_parent == parent);

  REQUIRE(taskflow.find_task("child_task").has_value() == false);
}

TEST_CASE("TaskQuery.NoModuleRecursion" * doctest::timeout(300)) {

  tf::Taskflow subflow;
  auto module_task = subflow.emplace([](){}).name("module_inner");

  tf::Taskflow taskflow;
  auto parent = taskflow.composed_of(subflow).name("composed");

  REQUIRE(taskflow.has_task("composed") == true);
  REQUIRE(taskflow.has_task("module_inner") == false);

  auto found = taskflow.find_task("composed");
  REQUIRE(found.has_value() == true);
  REQUIRE(*found == parent);

  REQUIRE(taskflow.find_task("module_inner").has_value() == false);
}

TEST_CASE("TaskQuery.EmptyTaskflow" * doctest::timeout(300)) {

  tf::Taskflow taskflow;

  REQUIRE(taskflow.has_task("anything") == false);
  REQUIRE(taskflow.find_task("anything").has_value() == false);
  REQUIRE(taskflow.has_task("") == false);
}
