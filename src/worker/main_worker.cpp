#include <iostream>
#include <string>
#include <cstdlib> // For EXIT_FAILURE, EXIT_SUCCESS

#include "Worker.h" // Our Worker class
#include "common/SystemError.h" // Our custom error class

/**
 * @brief Main function for the Worker executable.
 * This process will connect to its dedicated FIFO and start processing tasks.
 *
 * Usage: ./worker <worker_id>
 *
 * Example: ./worker W1
 * Example: ./worker W2
 */
int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <worker_id>" << std::endl;
        return EXIT_FAILURE;
    }

    std::string worker_id = argv[1];

    try {
        Worker worker(worker_id); // Initialize the worker and connect to its FIFO
        worker.startListening(); // Start the worker's main task processing loop

    } catch (const SystemError& e) {
        std::cerr << "Worker " << worker_id << " encountered a system error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    } catch (const std::exception& e) {
        std::cerr << "Worker " << worker_id << " encountered an unexpected error: " << e.what() << std::endl;
        return EXIT_FAILURE;
    } catch (...) {
        std::cerr << "Worker " << worker_id << " encountered an unknown error." << std::endl;
        return EXIT_FAILURE;
    }

    std::cout << "Worker " << worker_id << ": Exited successfully." << std::endl;
    return EXIT_SUCCESS;
}