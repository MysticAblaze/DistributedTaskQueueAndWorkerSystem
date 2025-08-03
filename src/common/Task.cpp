#include "Task.h"
#include <sstream>   // For std::stringstream
#include <algorithm> // For std::transform, std::all_of
#include <numeric>   // For std::accumulate
#include <string_view> // C++17 string_view for efficient parsing
#include <stdexcept> // For std::invalid_argument, std::out_of_range
#include <utility>   // For std::move

// --- Base Task Class Implementation ---

Task::Task(TaskType type, const std::string& id)
    : m_type(type), m_id(id) {}

std::ostream& operator<<(std::ostream& os, const Task& task) {
    os << "[Task ID: " << task.m_id << ", Type: ";
    switch (task.m_type) {
        case TaskType::SIMPLE_CALCULATION: os << "SIMPLE_CALCULATION"; break;
        case TaskType::UNKNOWN: os << "UNKNOWN"; break;
        // Add cases for other task types
    }
    os << "]";
    return os;
}

std::unique_ptr<Task> Task::deserialize(const std::string& serialized_data) {
    // Find the first delimiter to extract task type and ID
    size_t first_delim_pos = serialized_data.find('|');
    if (first_delim_pos == std::string::npos) {
        throw std::runtime_error("Invalid serialized task format: missing first delimiter.");
    }

    std::string type_id_str_view =std::string(serialized_data.substr(0, first_delim_pos));

    // --- DEBUG PRINT ---
    std::cout << "DEBUG: Deserializing  '" << type_id_str_view<< std::endl;
    // --- END DEBUG PRINT ---
    
    // Explicitly convert string_views to std::string lvalues for clarity and to avoid temporary issues
    std::string actual_id;
    std::string actual_type_str;
    TaskType type = TaskType::UNKNOWN;
    // --- NEW PARSING LOGIC FOR TASK TYPE AND ID ---
    // Check for known task type prefixes and extract ID
    if (type_id_str_view.rfind("SIMPLE_CALCULATION_", 0) == 0) { // rfind(0) works for C++17 is same as starts_with in C++20; check for start string
        std::cout << "DEBUG: I am hitting here"<< std::endl;
        type = TaskType::SIMPLE_CALCULATION;
        actual_type_str = "SIMPLE_CALCULATION";
        actual_id = std::string(type_id_str_view.substr(std::string_view("SIMPLE_CALCULATION_").length()));
    }
    // Add more `else if` blocks here for other task types as they are introduced
    // Example:
    // else if (header_view.rfind("DATA_FETCH_", 0) == 0) {
    //     type = TaskType::ANOTHER_TASK_TYPE;
    //     actual_type_str = "ANOTHER_TASK_TYPE";
    //     actual_id = std::string(header_view.substr(std::string_view("ANOTHER_TASK_TYPE_").length()));
    // }
    // --- END NEW PARSING LOGIC ---

    // --- DEBUG PRINT ---
    std::cout << "DEBUG: Deserializing - Extracted Type: '" << actual_type_str << "', ID: '" << actual_id << "'" << std::endl;
    // --- END DEBUG PRINT ---

    if (actual_type_str == "SIMPLE_CALCULATION") {
        type = TaskType::SIMPLE_CALCULATION;
    }
    // Add more deserialization logic for other task types here using if constexpr or switch

    // The rest of the data is specific to the task type
    std::string_view task_specific_data_view = serialized_data.substr(first_delim_pos + 1);

    switch (type) {
        case TaskType::SIMPLE_CALCULATION: {
            // Format: OPERATION|OPERAND1,OPERAND2,...
            size_t op_delim_pos = task_specific_data_view.find(',');
            if (op_delim_pos == std::string::npos) {
                throw std::runtime_error("Invalid SimpleCalculationTask format: missing operation delimiter.");
            }
            // Explicitly convert string_views to std::string lvalues
            std::string actual_operation = std::string(task_specific_data_view.substr(0, op_delim_pos));
            std::string operands_str = std::string(task_specific_data_view.substr(op_delim_pos + 1));

            std::vector<double> operands;
            std::stringstream ss(operands_str);
            std::string segment;
            while(std::getline(ss, segment, ',')) {
                try {
                    operands.push_back(std::stod(segment));
                } catch (const std::invalid_argument& e) {
                    throw std::runtime_error("Invalid operand in SimpleCalculationTask: " + segment);
                } catch (const std::out_of_range& e) {
                    throw std::runtime_error("Operand out of range in SimpleCalculationTask: " + segment);
                }
            }
            // Pass the explicit lvalues to make_unique
            // These arguments will now be copied/moved into the by-value constructor parameters.
            return std::make_unique<SimpleCalculationTask>(actual_id, actual_operation, operands);
        }
        case TaskType::UNKNOWN:
        default:
            throw std::runtime_error("Unknown task type encountered during deserialization: " + actual_type_str);
    }
}


// --- SimpleCalculationTask Class Implementation ---

// Constructor taking arguments by value and moving them into members
SimpleCalculationTask::SimpleCalculationTask(std::string id, std::string operation, std::vector<double> operands)
    : Task(TaskType::SIMPLE_CALCULATION, std::move(id)), // Move id to base class
      m_operation(std::move(operation)), // Move operation
      m_operands(std::move(operands)) {   // Move operands
    if (m_operands.empty()) {
        throw std::invalid_argument("SimpleCalculationTask requires at least one operand.");
    }
}

// Overloaded constructor for convenience (demonstrates overloading)
// Also taking arguments by value and moving them
SimpleCalculationTask::SimpleCalculationTask(std::string id, std::string operation, double op1, double op2)
    : Task(TaskType::SIMPLE_CALCULATION, std::move(id)),
      m_operation(std::move(operation)),
      m_operands({op1, op2}) {}


std::string SimpleCalculationTask::execute() const {
    std::stringstream result_ss;
    result_ss << "Task ID: " << m_id << " - ";

    if (m_operation == "add") {
        double sum = std::accumulate(m_operands.begin(), m_operands.end(), 0.0);
        result_ss << "Addition of " << m_operands.size() << " numbers: " << sum;
    } else if (m_operation == "subtract") {
        if (m_operands.size() < 2) {
            return "Error: Subtraction requires at least two operands.";
        }
        double diff = m_operands[0];
        for (size_t i = 1; i < m_operands.size(); ++i) {
            diff -= m_operands[i];
        }
        result_ss << "Subtraction: " << diff;
    } else if (m_operation == "multiply") {
        double product = std::accumulate(m_operands.begin(), m_operands.end(), 1.0, std::multiplies<double>());
        result_ss << "Multiplication of " << m_operands.size() << " numbers: " << product;
    } else if (m_operation == "divide") {
        if (m_operands.size() < 2) {
            return "Error: Division requires at least two operands.";
        }
        double quotient = m_operands[0];
        for (size_t i = 1; i < m_operands.size(); ++i) {
            if (m_operands[i] == 0.0) {
                return "Error: Division by zero!";
            }
            quotient /= m_operands[i];
        }
        result_ss << "Division: " << quotient;
    } else {
        result_ss << "Unknown operation: " << m_operation;
    }
    return result_ss.str();
}

std::string SimpleCalculationTask::serialize() const {
    std::stringstream ss;
    ss << "SIMPLE_CALCULATION_" << m_id << "|" << m_operation;
    for (double op : m_operands) {
        ss << "," << op;
    }
    return ss.str();
}