#include <iostream>
#include <string>
#include <cstdlib> // For EXIT_SUCCESS, EXIT_FAILURE
#include <csignal> // For signal handling

#include "QueueManager.h" // Our QueueManager class

// Global pointer to QueueManager for signal handler
QueueManager* global_queue_manager = nullptr;

// Signal handler function
void signal_handler(int signum) {
    std::cout << "\nQueueManager: Received signal " << signum << ". Shutting down gracefully..." << std::endl;
    if (global_queue_manager) {
        global_queue_manager->stop();
    }
    // Exit the program after cleanup
    std::exit(EXIT_SUCCESS);
}

/**
 * @brief Main function for the Queue Manager executable.
 * This process will create and manage the central task queue and FIFOs.
 * It will listen for producer tasks and dispatch them to registered workers.
 *
 * Usage: ./queue_manager
 *
 * To stop: Press Ctrl+C or send SIGINT/SIGTERM.
 */
int main() {
    // Set up signal handler for graceful shutdown (Ctrl+C)
    std::signal(SIGINT, signal_handler);
    std::signal(SIGTERM, signal_handler);

    try {
        QueueManager manager;
        global_queue_manager = &manager; // Set global pointer for signal handler

        // For demonstration, register a couple of dummy workers initially.
        // In a real system, workers would register themselves.
        manager.registerWorker("worker_1");
        manager.registerWorker("worker_2");
        // manager.registerWorker("worker_3"); // Add more if you want

        manager.start(); // Start the main loop (this will block until stop() is called)

    } catch (const SystemError& e) {
        std::cerr << "QueueManager: A system error occurred: " << e.what() << std::endl;
        return EXIT_FAILURE;
    } catch (const std::exception& e) {
        std::cerr << "QueueManager: An unexpected error occurred: " << e.what() << std::endl;
        return EXIT_FAILURE;
    } catch (...) {
        std::cerr << "QueueManager: An unknown error occurred." << std::endl;
        return EXIT_FAILURE;
    }

    std::cout << "QueueManager: Exited successfully." << std::endl;
    return EXIT_SUCCESS;
}