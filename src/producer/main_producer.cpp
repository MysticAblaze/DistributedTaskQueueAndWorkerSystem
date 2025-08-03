#include <iostream>
#include <vector>
#include <string>
#include <cstdlib> // For std::exit
#include <chrono>  // For std::chrono::high_resolution_clock
#include <random>  // For std::mt19937, std::uniform_int_distribution
#include <utility> // For std::move

#include "Producer.h" // Our Producer class
#include "common/Task.h" // Our Task definitions
#include "common/SystemError.h" // Our custom error class

// Function to generate a unique task ID
std::string generate_task_id() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> distrib(10000, 99999);
    return "TASK_" + std::to_string(distrib(gen)) + "_" +
           std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
               std::chrono::high_resolution_clock::now().time_since_epoch()
           ).count());
}

/**
 * @brief Main function for the Producer executable.
 *
 * Usage: ./producer <producer_id> <task_type> [task_specific_args...]
 *
 * Example (SimpleCalculationTask):
 * ./producer P1 simple_calc add 10.5 20.3 5.0
 * ./producer P2 simple_calc multiply 2.0 3.0 4.0
 */
int main(int argc, char* argv[]) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " <producer_id> <task_type> [task_specific_args...]" << std::endl;
        std::cerr << "Example (SimpleCalculationTask): " << argv[0] << " P1 simple_calc add 10.5 20.3 5.0" << std::endl;
        return EXIT_FAILURE;
    }

    std::string producer_id = argv[1];
    std::string task_type_str = argv[2];

    try {
        Producer producer(producer_id); // Initialize the producer and connect to FIFO

        std::unique_ptr<Task> task;
        std::string task_id = generate_task_id();

        if (task_type_str == "simple_calc") {
            if (argc < 5) { // Need task_type, operation, and at least two operands
                std::cerr << "Usage for simple_calc: " << argv[0] << " <producer_id> simple_calc <operation> <operand1> [operand2...]" << std::endl;
                return EXIT_FAILURE;
            }
            std::string operation = argv[3];
            std::vector<double> operands;
            for (int i = 4; i < argc; ++i) {
                try {
                    operands.push_back(std::stod(argv[i]));
                } catch (const std::invalid_argument& e) {
                    std::cerr << "Error: Invalid operand '" << argv[i] << "': " << e.what() << std::endl;
                    return EXIT_FAILURE;
                } catch (const std::out_of_range& e) {
                    std::cerr << "Error: Operand out of range '" << argv[i] << "': " << e.what() << std::endl;
                    return EXIT_FAILURE;
                }
            }
            // Pass the explicit lvalues to make_unique using std::move
            // This casts them to rvalue references, allowing perfect forwarding to work correctly.
            task = std::make_unique<SimpleCalculationTask>(std::move(task_id), std::move(operation), std::move(operands));
        } else {
            std::cerr << "Error: Unknown task type '" << task_type_str << "'" << std::endl;
            return EXIT_FAILURE;
        }

        producer.sendTask(std::move(task)); // Send the created task

    } catch (const SystemError& e) {
        std::cerr << "Producer " << producer_id << " encountered a system error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    } catch (const std::exception& e) {
        std::cerr << "Producer " << producer_id << " encountered an unexpected error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    } catch (...) {
        std::cerr << "Producer " << producer_id << " encountered an unknown error." << std::endl;
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
