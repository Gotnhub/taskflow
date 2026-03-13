// This example demonstrates how to use has_task() and find_task()
// to query tasks by name in a taskflow.
//
// The example shows:
// 1. Checking if a task exists using has_task()
// 2. Finding a task using find_task()
// 3. Handling duplicate task names
// 4. Demonstrating that subflow/module tasks are not searched recursively

#include <taskflow/taskflow.hpp>

int main() {

  tf::Executor executor;
  tf::Taskflow taskflow("find_task_example");

  // Create some named tasks
  auto task_a = taskflow.emplace([]() {
    std::cout << "Executing Task A\n";
  }).name("task_a");

  auto task_b = taskflow.emplace([]() {
    std::cout << "Executing Task B\n";
  }).name("task_b");

  auto task_c = taskflow.emplace([]() {
    std::cout << "Executing Task C\n";
  }).name("task_c");

  // Set up dependencies
  task_a.precede(task_b, task_c);

  // ---------------------------------------------------------------
  // Example 1: Check if a task exists using has_task()
  // ---------------------------------------------------------------
  std::cout << "=== Example 1: has_task() ===\n";

  std::cout << "Has 'task_a': " << (taskflow.has_task("task_a") ? "yes" : "no") << "\n";
  std::cout << "Has 'task_b': " << (taskflow.has_task("task_b") ? "yes" : "no") << "\n";
  std::cout << "Has 'task_c': " << (taskflow.has_task("task_c") ? "yes" : "no") << "\n";
  std::cout << "Has 'nonexistent': " << (taskflow.has_task("nonexistent") ? "yes" : "no") << "\n";

  // ---------------------------------------------------------------
  // Example 2: Find a task using find_task()
  // ---------------------------------------------------------------
  std::cout << "\n=== Example 2: find_task() ===\n";

  if (auto found = taskflow.find_task("task_a")) {
    std::cout << "Found task: " << found->name() << "\n";
  } else {
    std::cout << "Task 'task_a' not found\n";
  }

  if (auto found = taskflow.find_task("nonexistent")) {
    std::cout << "Found task: " << found->name() << "\n";
  } else {
    std::cout << "Task 'nonexistent' not found\n";
  }

  // ---------------------------------------------------------------
  // Example 3: Duplicate task names
  // find_task returns the first matching task
  // ---------------------------------------------------------------
  std::cout << "\n=== Example 3: Duplicate task names ===\n";

  auto task_dup1 = taskflow.emplace([]() {
    std::cout << "Executing Duplicate Task 1\n";
  }).name("duplicate");

  auto task_dup2 = taskflow.emplace([]() {
    std::cout << "Executing Duplicate Task 2\n";
  }).name("duplicate");

  std::cout << "Has 'duplicate': " << (taskflow.has_task("duplicate") ? "yes" : "no") << "\n";

  if (auto found = taskflow.find_task("duplicate")) {
    std::cout << "Found task with name: " << found->name() << "\n";
    // Note: found task should be task_dup1 (the first one created)
    std::cout << "Is first duplicate task: " << (*found == task_dup1 ? "yes" : "no") << "\n";
  }

  // ---------------------------------------------------------------
  // Example 4: Subflow tasks are not searched recursively
  // ---------------------------------------------------------------
  std::cout << "\n=== Example 4: Subflow tasks not searched ===\n";

  auto subflow_task = taskflow.emplace([](tf::Subflow& sf) {
    std::cout << "Executing Subflow Task\n";
    auto inner_task = sf.emplace([]() {
      std::cout << "Executing Inner Task\n";
    }).name("inner_task");
  }).name("subflow_task");

  // inner_task is inside the subflow, so it won't be found
  std::cout << "Has 'subflow_task': " << (taskflow.has_task("subflow_task") ? "yes" : "no") << "\n";
  std::cout << "Has 'inner_task': " << (taskflow.has_task("inner_task") ? "yes" : "no") << "\n";

  // ---------------------------------------------------------------
  // Example 5: Module tasks - composed_of
  // ---------------------------------------------------------------
  std::cout << "\n=== Example 5: Module tasks ===\n";

  tf::Taskflow module_taskflow("module");
  auto module_inner = module_taskflow.emplace([]() {
    std::cout << "Executing Module Inner Task\n";
  }).name("module_inner");

  auto module_task = taskflow.composed_of(module_taskflow).name("module_task");

  // module_task is a first-level task
  std::cout << "Has 'module_task': " << (taskflow.has_task("module_task") ? "yes" : "no") << "\n";
  // module_inner is inside the module, not a first-level task
  std::cout << "Has 'module_inner': " << (taskflow.has_task("module_inner") ? "yes" : "no") << "\n";

  // ---------------------------------------------------------------
  // Run the taskflow
  // ---------------------------------------------------------------
  std::cout << "\n=== Running Taskflow ===\n";
  executor.run(taskflow).wait();

  // ---------------------------------------------------------------
  // Dump the taskflow graph
  // ---------------------------------------------------------------
  std::cout << "\n=== Taskflow Graph (DOT format) ===\n";
  taskflow.dump(std::cout);

  return 0;
}
