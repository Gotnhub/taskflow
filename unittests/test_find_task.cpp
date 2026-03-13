#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN

#include <doctest.h>
#include <taskflow/taskflow.hpp>

// --------------------------------------------------------
// Testcase: has_task and find_task basic functionality
// --------------------------------------------------------
TEST_CASE("FindTask.Basic" * doctest::timeout(300)) {

  tf::Taskflow taskflow;

  SUBCASE("FindExistingTask") {
    auto task_a = taskflow.emplace([](){}).name("task_a");
    auto task_b = taskflow.emplace([](){}).name("task_b");
    auto task_c = taskflow.emplace([](){}).name("task_c");

    // Test has_task for existing tasks
    REQUIRE(taskflow.has_task("task_a") == true);
    REQUIRE(taskflow.has_task("task_b") == true);
    REQUIRE(taskflow.has_task("task_c") == true);

    // Test find_task for existing tasks
    auto found_a = taskflow.find_task("task_a");
    REQUIRE(found_a.has_value() == true);
    REQUIRE(found_a->name() == "task_a");
    REQUIRE(*found_a == task_a);

    auto found_b = taskflow.find_task("task_b");
    REQUIRE(found_b.has_value() == true);
    REQUIRE(found_b->name() == "task_b");
    REQUIRE(*found_b == task_b);

    auto found_c = taskflow.find_task("task_c");
    REQUIRE(found_c.has_value() == true);
    REQUIRE(found_c->name() == "task_c");
    REQUIRE(*found_c == task_c);
  }

  SUBCASE("FindNonExistentTask") {
    auto task_a = taskflow.emplace([](){}).name("task_a");

    // Test has_task for non-existent task
    REQUIRE(taskflow.has_task("non_existent") == false);
    REQUIRE(taskflow.has_task("task_b") == false);
    REQUIRE(taskflow.has_task("") == false);

    // Test find_task for non-existent task
    auto found = taskflow.find_task("non_existent");
    REQUIRE(found.has_value() == false);

    auto found_empty = taskflow.find_task("");
    REQUIRE(found_empty.has_value() == false);
  }

  SUBCASE("EmptyTaskflow") {
    // Test on empty taskflow
    REQUIRE(taskflow.has_task("any_task") == false);
    auto found = taskflow.find_task("any_task");
    REQUIRE(found.has_value() == false);
  }
}

// --------------------------------------------------------
// Testcase: Empty string task name
// --------------------------------------------------------
TEST_CASE("FindTask.EmptyStringName" * doctest::timeout(300)) {

  tf::Taskflow taskflow;

  SUBCASE("UnnamedTask") {
    // Tasks without explicit names have empty string names
    auto unnamed_task = taskflow.emplace([](){});
    
    // An unnamed task should be findable by empty string
    REQUIRE(taskflow.has_task("") == true);
    
    auto found = taskflow.find_task("");
    REQUIRE(found.has_value() == true);
    REQUIRE(found->name() == "");
    REQUIRE(*found == unnamed_task);
  }

  SUBCASE("ExplicitEmptyName") {
    // Task with explicitly set empty name
    auto task = taskflow.emplace([](){}).name("");
    
    REQUIRE(taskflow.has_task("") == true);
    
    auto found = taskflow.find_task("");
    REQUIRE(found.has_value() == true);
    REQUIRE(found->name() == "");
  }

  SUBCASE("MultipleUnnamedTasks") {
    // Multiple tasks with empty names
    auto task1 = taskflow.emplace([](){});
    auto task2 = taskflow.emplace([](){});
    auto task3 = taskflow.emplace([](){});

    // has_task should return true
    REQUIRE(taskflow.has_task("") == true);
    
    // find_task should return the first one
    auto found = taskflow.find_task("");
    REQUIRE(found.has_value() == true);
    REQUIRE(*found == task1);  // First unnamed task
  }
}

// --------------------------------------------------------
// Testcase: Duplicate task names
// --------------------------------------------------------
TEST_CASE("FindTask.DuplicateNames" * doctest::timeout(300)) {

  tf::Taskflow taskflow;

  SUBCASE("TwoTasksSameName") {
    auto task_first = taskflow.emplace([](){}).name("duplicate");
    auto task_second = taskflow.emplace([](){}).name("duplicate");

    // has_task should return true
    REQUIRE(taskflow.has_task("duplicate") == true);

    // find_task should return the first one encountered
    auto found = taskflow.find_task("duplicate");
    REQUIRE(found.has_value() == true);
    REQUIRE(*found == task_first);
    REQUIRE(*found != task_second);
  }

  SUBCASE("MultipleTasksSameName") {
    std::vector<tf::Task> tasks;
    for (int i = 0; i < 10; ++i) {
      tasks.emplace_back(taskflow.emplace([](){}).name("shared_name"));
    }

    REQUIRE(taskflow.has_task("shared_name") == true);

    auto found = taskflow.find_task("shared_name");
    REQUIRE(found.has_value() == true);
    REQUIRE(*found == tasks[0]);  // First task
  }

  SUBCASE("MixedNamedAndUnnamed") {
    auto unnamed1 = taskflow.emplace([](){});
    auto named = taskflow.emplace([](){}).name("named");
    auto unnamed2 = taskflow.emplace([](){});

    // Empty string should match the first unnamed task
    auto found_empty = taskflow.find_task("");
    REQUIRE(found_empty.has_value() == true);
    REQUIRE(*found_empty == unnamed1);

    // Named task should be found correctly
    auto found_named = taskflow.find_task("named");
    REQUIRE(found_named.has_value() == true);
    REQUIRE(*found_named == named);
  }
}

// --------------------------------------------------------
// Testcase: Subflow tasks are not searched recursively
// --------------------------------------------------------
TEST_CASE("FindTask.SubflowNotRecursive" * doctest::timeout(300)) {

  tf::Taskflow taskflow;
  tf::Executor executor;

  SUBCASE("SubflowInnerTaskNotFound") {
    tf::Task inner_task;
    
    auto subflow_task = taskflow.emplace([&inner_task](tf::Subflow& sf) {
      inner_task = sf.emplace([](){}).name("inner_task");
    }).name("subflow_task");

    // Before execution, subflow is not expanded
    REQUIRE(taskflow.has_task("subflow_task") == true);
    REQUIRE(taskflow.has_task("inner_task") == false);

    auto found_subflow = taskflow.find_task("subflow_task");
    REQUIRE(found_subflow.has_value() == true);
    REQUIRE(*found_subflow == subflow_task);

    auto found_inner = taskflow.find_task("inner_task");
    REQUIRE(found_inner.has_value() == false);
  }

  SUBCASE("SubflowWithRetainedGraph") {
    tf::Task inner_task;
    
    auto subflow_task = taskflow.emplace([&inner_task](tf::Subflow& sf) {
      inner_task = sf.emplace([](){}).name("inner_task");
      sf.retain(true);
    }).name("subflow_task");

    // Run the taskflow to expand the subflow
    executor.run(taskflow).wait();

    // Even after execution with retain, inner_task is not a first-level task
    REQUIRE(taskflow.has_task("subflow_task") == true);
    REQUIRE(taskflow.has_task("inner_task") == false);
  }

  SUBCASE("NestedSubflow") {
    auto outer_subflow = taskflow.emplace([](tf::Subflow& sf) {
      auto inner_subflow = sf.emplace([](tf::Subflow& inner_sf) {
        inner_sf.emplace([](){}).name("deep_inner_task");
      }).name("inner_subflow");
    }).name("outer_subflow");

    REQUIRE(taskflow.has_task("outer_subflow") == true);
    REQUIRE(taskflow.has_task("inner_subflow") == false);
    REQUIRE(taskflow.has_task("deep_inner_task") == false);
  }
}

// --------------------------------------------------------
// Testcase: Module tasks (composed_of) are not searched recursively
// --------------------------------------------------------
TEST_CASE("FindTask.ModuleNotRecursive" * doctest::timeout(300)) {

  tf::Taskflow taskflow;
  tf::Executor executor;

  SUBCASE("ModuleInnerTaskNotFound") {
    tf::Taskflow module;
    auto module_inner = module.emplace([](){}).name("module_inner");

    auto module_task = taskflow.composed_of(module).name("module_task");

    // Module task itself is a first-level task
    REQUIRE(taskflow.has_task("module_task") == true);
    
    auto found_module = taskflow.find_task("module_task");
    REQUIRE(found_module.has_value() == true);
    REQUIRE(*found_module == module_task);

    // Inner task of the module is not a first-level task
    REQUIRE(taskflow.has_task("module_inner") == false);
    
    auto found_inner = taskflow.find_task("module_inner");
    REQUIRE(found_inner.has_value() == false);
  }

  SUBCASE("MultipleModules") {
    tf::Taskflow module1, module2;
    
    auto m1_inner = module1.emplace([](){}).name("module1_inner");
    auto m2_inner = module2.emplace([](){}).name("module2_inner");

    auto comp1 = taskflow.composed_of(module1).name("comp1");
    auto comp2 = taskflow.composed_of(module2).name("comp2");

    // Module tasks are found
    REQUIRE(taskflow.has_task("comp1") == true);
    REQUIRE(taskflow.has_task("comp2") == true);

    // Inner tasks are not found
    REQUIRE(taskflow.has_task("module1_inner") == false);
    REQUIRE(taskflow.has_task("module2_inner") == false);
  }
}

// --------------------------------------------------------
// Testcase: Complex scenarios
// --------------------------------------------------------
TEST_CASE("FindTask.ComplexScenarios" * doctest::timeout(300)) {

  tf::Taskflow taskflow;
  tf::Executor executor;

  SUBCASE("TaskTypes") {
    // Static task
    auto static_task = taskflow.emplace([](){}).name("static_task");
    REQUIRE(taskflow.has_task("static_task") == true);

    // Condition task
    auto cond_task = taskflow.emplace([](){ return 0; }).name("cond_task");
    REQUIRE(taskflow.has_task("cond_task") == true);

    // Placeholder task
    auto placeholder_task = taskflow.placeholder().name("placeholder_task");
    REQUIRE(taskflow.has_task("placeholder_task") == true);

    // Subflow task
    auto subflow_task = taskflow.emplace([](tf::Subflow&){}).name("subflow_task");
    REQUIRE(taskflow.has_task("subflow_task") == true);

    // Runtime task
    auto runtime_task = taskflow.emplace([](tf::Runtime&){}).name("runtime_task");
    REQUIRE(taskflow.has_task("runtime_task") == true);
  }

  SUBCASE("AfterClear") {
    auto task = taskflow.emplace([](){}).name("task");
    REQUIRE(taskflow.has_task("task") == true);

    taskflow.clear();
    REQUIRE(taskflow.has_task("task") == false);
    REQUIRE(taskflow.find_task("task").has_value() == false);
  }

  SUBCASE("AfterErase") {
    auto task_a = taskflow.emplace([](){}).name("task_a");
    auto task_b = taskflow.emplace([](){}).name("task_b");
    
    REQUIRE(taskflow.has_task("task_a") == true);
    REQUIRE(taskflow.has_task("task_b") == true);

    taskflow.erase(task_a);
    
    REQUIRE(taskflow.has_task("task_a") == false);
    REQUIRE(taskflow.has_task("task_b") == true);
  }

  SUBCASE("ManyTasks") {
    const int N = 1000;
    std::vector<tf::Task> tasks;
    
    for (int i = 0; i < N; ++i) {
      tasks.emplace_back(taskflow.emplace([](){}).name("task_" + std::to_string(i)));
    }

    // Check all tasks can be found
    for (int i = 0; i < N; ++i) {
      std::string name = "task_" + std::to_string(i);
      REQUIRE(taskflow.has_task(name) == true);
      
      auto found = taskflow.find_task(name);
      REQUIRE(found.has_value() == true);
      REQUIRE(*found == tasks[i]);
    }

    // Check non-existent task
    REQUIRE(taskflow.has_task("task_1001") == false);
  }
}

// --------------------------------------------------------
// Testcase: Thread safety (const methods should be safe)
// --------------------------------------------------------
TEST_CASE("FindTask.ThreadSafety" * doctest::timeout(300)) {

  SUBCASE("ConcurrentReads") {
    tf::Taskflow taskflow;
    
    // Create many tasks
    for (int i = 0; i < 100; ++i) {
      taskflow.emplace([](){}).name("task_" + std::to_string(i));
    }

    std::vector<std::thread> threads;
    std::atomic<int> found_count{0};

    // Multiple threads reading concurrently
    for (int t = 0; t < 4; ++t) {
      threads.emplace_back([&]() {
        for (int i = 0; i < 100; ++i) {
          std::string name = "task_" + std::to_string(i);
          if (taskflow.has_task(name)) {
            auto found = taskflow.find_task(name);
            if (found.has_value()) {
              found_count++;
            }
          }
        }
      });
    }

    for (auto& t : threads) {
      t.join();
    }

    REQUIRE(found_count == 400);  // 4 threads * 100 tasks
  }
}
