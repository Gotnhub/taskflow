/**
 This program demonstrates how to query tasks by name using has_task and find_task.

 The example shows:
 1. Basic usage of has_task and find_task
 2. Behavior with multiple tasks having the same name
 3. Non-recursive behavior (not searching into subflows)
*/

#include <taskflow/taskflow.hpp>

int main() {

  tf::Taskflow taskflow("task_query");

  auto A = taskflow.emplace([]() { std::cout << "TaskA\n"; }).name("A");
  auto B = taskflow.emplace([]() { std::cout << "TaskB\n"; }).name("B");
  auto C = taskflow.emplace([]() { std::cout << "TaskC\n"; }).name("C");

  std::cout << "=== Basic Query ===\n";

  if(taskflow.has_task("A")) {
    std::cout << "Taskflow has task 'A'\n";
  }

  auto task_b = taskflow.find_task("B");
  if(task_b) {
    std::cout << "Found task '" << task_b->name() << "'\n";
  }

  if(!taskflow.has_task("non_existent")) {
    std::cout << "Task 'non_existent' not found\n";
  }

  std::cout << "\n=== Multiple Tasks with Same Name ===\n";

  auto D1 = taskflow.emplace([]() { std::cout << "D1\n"; }).name("D");
  auto D2 = taskflow.emplace([]() { std::cout << "D2\n"; }).name("D");

  if(taskflow.has_task("D")) {
    std::cout << "Taskflow has task(s) named 'D'\n";
  }

  auto first_d = taskflow.find_task("D");
  if(first_d && *first_d == D1) {
    std::cout << "find_task('D') returns the first encountered 'D' task\n";
  }

  std::cout << "\n=== Non-recursive into Subflow ===\n";

  auto parent = taskflow.emplace([](tf::Subflow& sf) {
    sf.emplace([](){}).name("child_task");
  }).name("parent");

  if(!taskflow.has_task("child_task")) {
    std::cout << "'child_task' inside subflow is NOT found at top level\n";
  }

  if(taskflow.has_task("parent")) {
    std::cout << "The parent subflow task itself IS found\n";
  }

  std::cout << "\n=== Empty String Name ===\n";

  auto empty_name_task = taskflow.emplace([](){});
  if(taskflow.has_task("")) {
    std::cout << "Task with empty string name found\n";
  }

  std::cout << "\n=== Task Query Demo Completed ===\n";

  return 0;
}
