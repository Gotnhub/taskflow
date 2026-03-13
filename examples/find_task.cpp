/**
 This program demonstrates how to find tasks by name in a taskflow.

 We create a taskflow with several named tasks and show how to:
 1. Check if a task with a given name exists using has_task
 2. Find a task by name using find_task
 3. Handle the case when multiple tasks have the same name
 4. Show that subflow tasks are not searched
*/

#include <taskflow/taskflow.hpp>

int main() {

  tf::Executor executor;
  tf::Taskflow taskflow("Find Task Demo");

  // Create several named tasks
  auto A = taskflow.emplace([](){ std::cout << "Task A\n"; }).name("A");
  auto B = taskflow.emplace([](){ std::cout << "Task B\n"; }).name("B");
  auto C = taskflow.emplace([](){ std::cout << "Task C\n"; }).name("C");
  
  // Create a subflow task with internal tasks
  auto D = taskflow.emplace([](tf::Subflow& sf){
    std::cout << "Task D (subflow)\n";
    auto D1 = sf.emplace([](){ std::cout << "  Subtask D1\n"; }).name("D1");
    auto D2 = sf.emplace([](){ std::cout << "  Subtask D2\n"; }).name("D2");
    D1.precede(D2);
    sf.retain(true);
  }).name("D");

  A.precede(B, C);
  D.succeed(B, C);

  std::cout << "=== Taskflow Structure ===\n";
  taskflow.dump(std::cout);

  std::cout << "\n=== Using has_task ===\n";
  
  // Check if tasks exist
  std::cout << "has_task(\"A\"): " << (taskflow.has_task("A") ? "true" : "false") << "\n";
  std::cout << "has_task(\"B\"): " << (taskflow.has_task("B") ? "true" : "false") << "\n";
  std::cout << "has_task(\"D\"): " << (taskflow.has_task("D") ? "true" : "false") << "\n";
  
  // Check for non-existent task
  std::cout << "has_task(\"X\"): " << (taskflow.has_task("X") ? "true" : "false") << "\n";
  
  // Check for subflow internal task (should not be found)
  std::cout << "has_task(\"D1\"): " << (taskflow.has_task("D1") ? "true" : "false") 
            << " (subflow task, not found)\n";
  
  // Check for empty string
  std::cout << "has_task(\"\"): " << (taskflow.has_task("") ? "true" : "false") << "\n";

  std::cout << "\n=== Using find_task ===\n";
  
  // Find existing tasks
  if(auto task = taskflow.find_task("A")) {
    std::cout << "Found task: " << task->name() 
              << ", type: " << tf::to_string(task->type()) << "\n";
  }
  
  if(auto task = taskflow.find_task("B")) {
    std::cout << "Found task: " << task->name() 
              << ", num_successors: " << task->num_successors() << "\n";
  }
  
  // Try to find non-existent task
  if(auto task = taskflow.find_task("X")) {
    std::cout << "Found task: " << task->name() << "\n";
  } else {
    std::cout << "Task \"X\" not found\n";
  }
  
  // Try to find subflow internal task (should not be found)
  if(auto task = taskflow.find_task("D1")) {
    std::cout << "Found task: " << task->name() << "\n";
  } else {
    std::cout << "Task \"D1\" not found (it's inside a subflow)\n";
  }

  std::cout << "\n=== Multiple tasks with same name ===\n";
  
  // Create another taskflow with duplicate names
  tf::Taskflow taskflow2("Duplicate Names");
  
  auto task1 = taskflow2.emplace([](){}).name("task");
  auto task2 = taskflow2.emplace([](){}).name("task");
  auto task3 = taskflow2.emplace([](){}).name("task");
  
  task1.precede(task2);
  task2.precede(task3);
  
  std::cout << "has_task(\"task\"): " << (taskflow2.has_task("task") ? "true" : "false") << "\n";
  
  if(auto task = taskflow2.find_task("task")) {
    std::cout << "find_task(\"task\") returns the first matching task\n";
    std::cout << "  Task address: " << &(*task) << "\n";
    std::cout << "  num_successors: " << task->num_successors() << "\n";
    std::cout << "  (This is task1, which has one successor)\n";
  }

  std::cout << "\n=== Running the taskflow ===\n";
  executor.run(taskflow).wait();

  return 0;
}
