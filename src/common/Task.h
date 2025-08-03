#ifndef TASK_H
#define TASK_H

#include <string>    // For std::string
#include <vector>    // For std::vector (if task has multiple arguments)
#include <iostream>  // For std::ostream (for operator<<)
#include <memory>    // For std::unique_ptr (for polymorphic tasks)
#include <stdexcept> // For std::runtime_error

/**
 * @brief Enum to identify different types of tasks.
 * Used for serialization/deserialization to know which derived class to create.
 */
enum class TaskType {
    UNKNOWN = 0,
    SIMPLE_CALCULATION,
    // Add more task types here as needed
};

/**
 * @brief Base class for all tasks in the system.
 * Demonstrates OOP with polymorphism.
 */
class Task {
protected:
    TaskType m_type;
    std::string m_id; // Unique ID for the task

public:
    /**
     * @brief Constructs a Task object.
     * @param type The type of the task.
     * @param id The unique ID for the task.
     */
    Task(TaskType type, const std::string& id);

    /**
     * @brief Virtual destructor to ensure proper cleanup of derived classes.
     */
    virtual ~Task() = default;

    /**
     * @brief Pure virtual method to execute the task logic.
     * This method must be implemented by derived classes (overriding).
     * @return A string representing the result of the task execution.
     */
    virtual std::string execute() const = 0;

    /**
     * @brief Pure virtual method to serialize the task into a string for IPC.
     * This method must be implemented by derived classes (overriding).
     * @return A string representation of the task.
     */
    virtual std::string serialize() const = 0;

    /**
     * @brief Static factory method to deserialize a task from a string.
     * This will use structured bindings and potentially if constexpr later.
     * @param serialized_data The string containing the serialized task.
     * @return A unique_ptr to the deserialized Task object.
     * @throws std::runtime_error if deserialization fails or type is unknown.
     */
    static std::unique_ptr<Task> deserialize(const std::string& serialized_data);

    /**
     * @brief Get the type of the task.
     * @return The TaskType enum value.
     */
    TaskType getType() const { return m_type; }

    /**
     * @brief Get the ID of the task.
     * @return The task ID string.
     */
    const std::string& getId() const { return m_id; }

    /**
     * @brief Overloads the stream insertion operator for easy printing of Task objects.
     * This will be a non-member function.
     */
    friend std::ostream& operator<<(std::ostream& os, const Task& task);
};

/**
 * @brief A concrete derived task class for simple arithmetic calculations.
 * Demonstrates a specific task implementation.
 */
class SimpleCalculationTask : public Task {
private:
    std::string m_operation; // e.g., "add", "subtract", "multiply"
    std::vector<double> m_operands;

public:
    /**
     * @brief Constructs a SimpleCalculationTask.
     * Arguments are passed by value and then moved into member variables.
     * @param id The unique ID for the task.
     * @param operation The arithmetic operation (e.g., "add", "subtract").
     * @param operands A vector of numbers to perform the operation on.
     */
    SimpleCalculationTask(std::string id, std::string operation, std::vector<double> operands); // Changed to pass by value

    /**
     * @brief Executes the simple calculation task.
     * @return A string representing the result of the task execution.
     */
    std::string execute() const override;

    /**
     * @brief Serializes the SimpleCalculationTask into a string.
     * Format: "TYPE_ID|OPERATION|OPERAND1,OPERAND2,..."
     * @return A string representation of the task.
     */
    std::string serialize() const override;

    // Overloaded constructor for convenience (demonstrates overloading)
    // Also changed to pass by value
    SimpleCalculationTask(std::string id, std::string operation, double op1, double op2);
};

#endif // TASK_H