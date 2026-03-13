#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN

#include <doctest.h>
#include <taskflow/taskflow.hpp>
#include <taskflow/algorithm/module.hpp>

// --------------------------------------------------------
// Testcase: has_task
// --------------------------------------------------------
TEST_CASE("has_task" * doctest::timeout(300)) {
  
  SUBCASE("Basic") {
    tf::Taskflow taskflow;
    
    auto A = taskflow.emplace([](){}).name("A");
    auto B = taskflow.emplace([](){}).name("B");
    auto C = taskflow.emplace([](){}).name("C");
    
    REQUIRE(taskflow.has_task("A") == true);
    REQUIRE(taskflow.has_task("B") == true);
    REQUIRE(taskflow.has_task("C") == true);
    REQUIRE(taskflow.has_task("D") == false);
    REQUIRE(taskflow.has_task("X") == false);
  }
  
  SUBCASE("EmptyTaskflow") {
    tf::Taskflow taskflow;
    REQUIRE(taskflow.has_task("A") == false);
    REQUIRE(taskflow.has_task("") == false);
  }
  
  SUBCASE("EmptyStringName") {
    tf::Taskflow taskflow;
    
    auto A = taskflow.emplace([](){}).name("");
    auto B = taskflow.emplace([](){}).name("B");
    
    REQUIRE(taskflow.has_task("") == true);
    REQUIRE(taskflow.has_task("B") == true);
  }
  
  SUBCASE("MultipleTasksWithSameName") {
    tf::Taskflow taskflow;
    
    auto t1 = taskflow.emplace([](){}).name("task");
    auto t2 = taskflow.emplace([](){}).name("task");
    auto t3 = taskflow.emplace([](){}).name("task");
    
    REQUIRE(taskflow.has_task("task") == true);
  }
  
  SUBCASE("NotSearchingSubflowTasks") {
    tf::Taskflow taskflow;
    tf::Executor executor;
    
    auto A = taskflow.emplace([](){}).name("A");
    auto B = taskflow.emplace([](tf::Subflow& sf){
      auto sub1 = sf.emplace([](){}).name("sub1");
      auto sub2 = sf.emplace([](){}).name("sub2");
      sf.retain(true);
    }).name("B");
    
    REQUIRE(taskflow.has_task("A") == true);
    REQUIRE(taskflow.has_task("B") == true);
    REQUIRE(taskflow.has_task("sub1") == false);
    REQUIRE(taskflow.has_task("sub2") == false);
  }
  
  SUBCASE("NotSearchingModuleTasks") {
    tf::Taskflow taskflow;
    tf::Taskflow module;
    
    auto mA = module.emplace([](){}).name("module_A");
    auto mB = module.emplace([](){}).name("module_B");
    
    auto A = taskflow.emplace([](){}).name("A");
    auto mod = taskflow.composed_of(module).name("module");
    
    REQUIRE(taskflow.has_task("A") == true);
    REQUIRE(taskflow.has_task("module") == true);
    REQUIRE(taskflow.has_task("module_A") == false);
    REQUIRE(taskflow.has_task("module_B") == false);
  }
}

// --------------------------------------------------------
// Testcase: find_task
// --------------------------------------------------------
TEST_CASE("find_task" * doctest::timeout(300)) {
  
  SUBCASE("Basic") {
    tf::Taskflow taskflow;
    
    auto A = taskflow.emplace([](){}).name("A");
    auto B = taskflow.emplace([](){}).name("B");
    auto C = taskflow.emplace([](){}).name("C");
    
    auto found_A = taskflow.find_task("A");
    REQUIRE(found_A.has_value() == true);
    REQUIRE(found_A->name() == "A");
    REQUIRE(*found_A == A);
    
    auto found_B = taskflow.find_task("B");
    REQUIRE(found_B.has_value() == true);
    REQUIRE(found_B->name() == "B");
    REQUIRE(*found_B == B);
    
    auto found_X = taskflow.find_task("X");
    REQUIRE(found_X.has_value() == false);
  }
  
  SUBCASE("EmptyTaskflow") {
    tf::Taskflow taskflow;
    
    auto found = taskflow.find_task("A");
    REQUIRE(found.has_value() == false);
  }
  
  SUBCASE("EmptyStringName") {
    tf::Taskflow taskflow;
    
    auto A = taskflow.emplace([](){}).name("");
    auto B = taskflow.emplace([](){}).name("B");
    
    auto found_empty = taskflow.find_task("");
    REQUIRE(found_empty.has_value() == true);
    REQUIRE(found_empty->name() == "");
    REQUIRE(*found_empty == A);
    
    auto found_B = taskflow.find_task("B");
    REQUIRE(found_B.has_value() == true);
    REQUIRE(found_B->name() == "B");
  }
  
  SUBCASE("MultipleTasksWithSameName") {
    tf::Taskflow taskflow;
    
    auto t1 = taskflow.emplace([](){}).name("task");
    auto t2 = taskflow.emplace([](){}).name("task");
    auto t3 = taskflow.emplace([](){}).name("task");
    
    t1.precede(t2);
    t2.precede(t3);
    
    auto found = taskflow.find_task("task");
    REQUIRE(found.has_value() == true);
    REQUIRE(found->name() == "task");
    REQUIRE(*found == t1);
    REQUIRE(found->num_successors() == 1);
    REQUIRE(found->num_predecessors() == 0);
  }
  
  SUBCASE("NotSearchingSubflowTasks") {
    tf::Taskflow taskflow;
    tf::Executor executor;
    
    auto A = taskflow.emplace([](){}).name("A");
    auto B = taskflow.emplace([](tf::Subflow& sf){
      auto sub1 = sf.emplace([](){}).name("sub1");
      auto sub2 = sf.emplace([](){}).name("sub2");
      sf.retain(true);
    }).name("B");
    
    auto found_A = taskflow.find_task("A");
    REQUIRE(found_A.has_value() == true);
    REQUIRE(found_A->name() == "A");
    
    auto found_B = taskflow.find_task("B");
    REQUIRE(found_B.has_value() == true);
    REQUIRE(found_B->name() == "B");
    
    auto found_sub1 = taskflow.find_task("sub1");
    REQUIRE(found_sub1.has_value() == false);
    
    auto found_sub2 = taskflow.find_task("sub2");
    REQUIRE(found_sub2.has_value() == false);
  }
  
  SUBCASE("NotSearchingModuleTasks") {
    tf::Taskflow taskflow;
    tf::Taskflow module;
    
    auto mA = module.emplace([](){}).name("module_A");
    auto mB = module.emplace([](){}).name("module_B");
    
    auto A = taskflow.emplace([](){}).name("A");
    auto mod = taskflow.composed_of(module).name("module");
    
    auto found_A = taskflow.find_task("A");
    REQUIRE(found_A.has_value() == true);
    REQUIRE(found_A->name() == "A");
    
    auto found_module = taskflow.find_task("module");
    REQUIRE(found_module.has_value() == true);
    REQUIRE(found_module->name() == "module");
    
    auto found_mA = taskflow.find_task("module_A");
    REQUIRE(found_mA.has_value() == false);
    
    auto found_mB = taskflow.find_task("module_B");
    REQUIRE(found_mB.has_value() == false);
  }
  
  SUBCASE("TaskWithDifferentTypes") {
    tf::Taskflow taskflow;
    
    auto static_task = taskflow.emplace([](){}).name("static");
    auto condition_task = taskflow.emplace([](){ return 0; }).name("condition");
    auto subflow_task = taskflow.emplace([](tf::Subflow&){}).name("subflow");
    auto runtime_task = taskflow.emplace([](tf::Runtime&){}).name("runtime");
    
    auto found_static = taskflow.find_task("static");
    REQUIRE(found_static.has_value() == true);
    REQUIRE(found_static->type() == tf::TaskType::STATIC);
    
    auto found_condition = taskflow.find_task("condition");
    REQUIRE(found_condition.has_value() == true);
    REQUIRE(found_condition->type() == tf::TaskType::CONDITION);
    
    auto found_subflow = taskflow.find_task("subflow");
    REQUIRE(found_subflow.has_value() == true);
    REQUIRE(found_subflow->type() == tf::TaskType::SUBFLOW);
    
    auto found_runtime = taskflow.find_task("runtime");
    REQUIRE(found_runtime.has_value() == true);
    REQUIRE(found_runtime->type() == tf::TaskType::RUNTIME);
  }
}

// --------------------------------------------------------
// Testcase: has_task and find_task consistency
// --------------------------------------------------------
TEST_CASE("Consistency" * doctest::timeout(300)) {
  
  tf::Taskflow taskflow;
  
  auto A = taskflow.emplace([](){}).name("A");
  auto B = taskflow.emplace([](){}).name("B");
  auto C = taskflow.emplace([](){}).name("");
  
  std::vector<std::string> names = {"A", "B", "", "C", "D"};
  
  for(const auto& name : names) {
    bool has = taskflow.has_task(name);
    auto found = taskflow.find_task(name);
    
    REQUIRE(has == found.has_value());
  }
}

// --------------------------------------------------------
// Testcase: After clear
// --------------------------------------------------------
TEST_CASE("AfterClear" * doctest::timeout(300)) {
  
  tf::Taskflow taskflow;
  
  auto A = taskflow.emplace([](){}).name("A");
  auto B = taskflow.emplace([](){}).name("B");
  
  REQUIRE(taskflow.has_task("A") == true);
  REQUIRE(taskflow.find_task("A").has_value() == true);
  
  taskflow.clear();
  
  REQUIRE(taskflow.has_task("A") == false);
  REQUIRE(taskflow.find_task("A").has_value() == false);
  REQUIRE(taskflow.has_task("B") == false);
  REQUIRE(taskflow.find_task("B").has_value() == false);
}

// --------------------------------------------------------
// Testcase: After move
// --------------------------------------------------------
TEST_CASE("AfterMove" * doctest::timeout(300)) {
  
  tf::Taskflow taskflow1;
  
  auto A = taskflow1.emplace([](){}).name("A");
  auto B = taskflow1.emplace([](){}).name("B");
  
  REQUIRE(taskflow1.has_task("A") == true);
  
  tf::Taskflow taskflow2(std::move(taskflow1));
  
  REQUIRE(taskflow1.has_task("A") == false);
  REQUIRE(taskflow1.has_task("B") == false);
  REQUIRE(taskflow2.has_task("A") == true);
  REQUIRE(taskflow2.has_task("B") == true);
  
  auto found = taskflow2.find_task("A");
  REQUIRE(found.has_value() == true);
  REQUIRE(found->name() == "A");
}
