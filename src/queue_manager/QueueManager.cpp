#include "QueueManager.h"
#include <iostream>  // For std::cout, std::cerr
#include <unistd.h>  // For read, write
#include <poll.h>    // For poll (to efficiently wait on producer FIFO)
#include <algorithm> // For std::remove
#include <chrono>    // For std::chrono::milliseconds
#include <string.h>  // For strerror

// --- QueueManager Class Implementation ---

QueueManager::QueueManager()
    : m_producer_in_fd(-1), m_running(false) { // m_producer_in_fd is initialized here
    std::cout << "QueueManager: Initializing..." << std::endl;
    createAndOpenProducerFifo();
}

QueueManager::~QueueManager() {
    std::cout << "QueueManager: Shutting down." << std::endl;
    stop(); // Ensure stop is called for cleanup

    // Close and remove producer FIFO
    try {
        IPCUtils::close_fd(m_producer_in_fd);
        IPCUtils::remove_fifo(PRODUCER_IN_FIFO_PATH);
    } catch (const SystemError& e) {
        std::cerr << "QueueManager: Error during producer FIFO cleanup: " << e.what() << std::endl;
    }

    // Close and remove all worker FIFOs
    for (auto const& [worker_id, fd] : m_worker_fds) {
        try {
            IPCUtils::close_fd(fd);
            IPCUtils::remove_fifo(WORKER_IN_FIFO_PREFIX + worker_id);
        } catch (const SystemError& e) {
            std::cerr << "QueueManager: Error during worker FIFO cleanup for " << worker_id << ": " << e.what() << std::endl;
        }
    }
}

void QueueManager::createAndOpenProducerFifo() {
    // Create the producer input FIFO (blocking write will wait for a reader)
    try {
        IPCUtils::create_fifo(PRODUCER_IN_FIFO_PATH, true); // Force recreate for clean start
        // Accessing m_producer_in_fd here, which is a member of QueueManager
        m_producer_in_fd = IPCUtils::open_fifo_read(PRODUCER_IN_FIFO_PATH,true); // Open for reading
    } catch (const SystemError& e) {
        std::cerr << "QueueManager: Failed to setup producer FIFO: " << e.what() << std::endl;
        throw; // Re-throw to indicate construction failure
    }
}

void QueueManager::registerWorker(const std::string& worker_id) {
    std::string worker_fifo_path = WORKER_IN_FIFO_PREFIX + worker_id;
    try {
        IPCUtils::create_fifo(worker_fifo_path, true); // Create worker's dedicated FIFO
        int fd = IPCUtils::open_fifo_write(worker_fifo_path); // Open for writing to worker
        std::lock_guard<std::mutex> lock(m_worker_mutex);
        m_worker_fds[worker_id] = fd;
        m_available_workers.push_back(worker_id);
        m_worker_available_cv.notify_one(); // Notify dispatch thread a worker is available
        std::cout << "QueueManager: Worker " << worker_id << " registered. FIFO: " << worker_fifo_path << std::endl;
    } catch (const SystemError& e) {
        std::cerr << "QueueManager: Failed to register worker " << worker_id << ": " << e.what() << std::endl;
        throw;
    }
}

void QueueManager::unregisterWorker(const std::string& worker_id) {
    std::lock_guard<std::mutex> lock(m_worker_mutex);
    auto it = m_worker_fds.find(worker_id);
    if (it != m_worker_fds.end()) {
        try {
            IPCUtils::close_fd(it->second); // Close the worker's FIFO
            IPCUtils::remove_fifo(WORKER_IN_FIFO_PREFIX + worker_id); // Remove it from filesystem
            m_worker_fds.erase(it);
            // Remove from available workers list
            m_available_workers.erase(std::remove(m_available_workers.begin(), m_available_workers.end(), worker_id), m_available_workers.end());
            std::cout << "QueueManager: Worker " << worker_id << " unregistered." << std::endl;
        } catch (const SystemError& e) {
            std::cerr << "QueueManager: Error unregistering worker " << worker_id << ": " << e.what() << std::endl;
        }
    } else {
        std::cout << "QueueManager: Worker " << worker_id << " not found for unregistration." << std::endl;
    }
}

void QueueManager::listenForProducerTasks() {
    char buffer[4096]; // Buffer for reading from FIFO
    std::string current_message_buffer; // To accumulate partial messages

    struct pollfd pfd;
    pfd.fd = m_producer_in_fd;
    pfd.events = POLLIN; // Monitor for read events

    std::cout << "QueueManager: Listening for producer tasks..." << std::endl;

    while (m_running) {
        // Use poll to wait for data on the FIFO with a timeout
        int ret = poll(&pfd, 1, 100); // 100ms timeout
        if (ret == -1) {
            if (errno == EINTR) continue; // Interrupted by signal, retry
            std::cerr << "QueueManager: Poll error on producer FIFO: " << strerror(errno) << std::endl;
            // Consider stopping or more robust error handling
            break;
        }

        if (ret == 0) { // Timeout, no data
            continue;
        }

        // Data is available to read
        ssize_t bytes_read = read(m_producer_in_fd, buffer, sizeof(buffer) - 1);
        if (bytes_read == -1) {
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // No data available right now (shouldn't happen with poll, but good practice)
                continue;
            }
            std::cerr << "QueueManager: Error reading from producer FIFO: " << strerror(errno) << std::endl;
            // Consider stopping or more robust error handling
            break;
        }
        if (bytes_read == 0) {
            // End of file (writer closed their end) - this can happen if a producer exits
            std::cout << "QueueManager: Producer FIFO reader detected EOF. Re-opening for new producers..." << std::endl;
            try {
                IPCUtils::close_fd(m_producer_in_fd);
                m_producer_in_fd = IPCUtils::open_fifo_read(PRODUCER_IN_FIFO_PATH); // Re-open
                pfd.fd = m_producer_in_fd; // Update pollfd
            } catch (const SystemError& e) {
                std::cerr << "QueueManager: Error re-opening producer FIFO: " << e.what() << std::endl;
                m_running = false; // Critical error, stop
            }
            continue;
        }

        buffer[bytes_read] = '\0'; // Null-terminate the read data
        current_message_buffer.append(buffer, bytes_read);

        // Process messages delimited by newline
        size_t newline_pos;
        while ((newline_pos = current_message_buffer.find('\n')) != std::string::npos) {
            std::string task_str = current_message_buffer.substr(0, newline_pos);
            current_message_buffer.erase(0, newline_pos + 1); // Remove processed part

            if (task_str.empty()) continue; // Skip empty lines

            try {
                std::unique_ptr<Task> task = Task::deserialize(task_str);
                std::cout << "QueueManager: Received task: " << *task << std::endl;
                m_task_queue.enqueue(std::move(task));
                // Notify dispatch thread that a new task is available
                m_worker_available_cv.notify_one();
            } catch (const std::exception& e) {
                std::cerr << "QueueManager: Error deserializing task: " << e.what() << " (Raw: '" << task_str << "')" << std::endl;
            }
        }
    }
    std::cout << "QueueManager: Producer listener thread stopped." << std::endl;
}

void QueueManager::dispatchTasks() {
    std::cout << "QueueManager: Dispatching tasks..." << std::endl;
    while (m_running) {
        std::unique_ptr<Task> task_to_dispatch;
        std::string worker_id_to_dispatch;

        {
            std::unique_lock<std::mutex> lock(m_worker_mutex);
            // Wait until there's a task AND an available worker
            m_worker_available_cv.wait(lock, [this]{
                return !m_running || (!m_task_queue.isEmpty() && !m_available_workers.empty());
            });

            if (!m_running) break; // Exit if manager is stopping

            if (m_task_queue.isEmpty() || m_available_workers.empty()) {
                // This condition should ideally not be hit if the wait predicate is correct,
                // but as a safeguard.
                continue;
            }

            task_to_dispatch = m_task_queue.dequeue();
            // Simple round-robin dispatching
            worker_id_to_dispatch = m_available_workers.front();
            m_available_workers.erase(m_available_workers.begin()); // Remove from available
        } // Release lock before writing to FIFO

        if (!task_to_dispatch) {
            std::cerr << "QueueManager: Attempted to dispatch a null task." << std::endl;
            continue;
        }

        // Get the worker's FIFO file descriptor
        int worker_fd = -1;
        {
            std::lock_guard<std::mutex> lock(m_worker_mutex); // Re-acquire lock to safely access m_worker_fds
            auto it = m_worker_fds.find(worker_id_to_dispatch);
            if (it != m_worker_fds.end()) {
                worker_fd = it->second;
            }
        }

        if (worker_fd != -1) {
            std::string serialized_task = task_to_dispatch->serialize();
            serialized_task += "\n"; // Add delimiter

            std::cout << "QueueManager: Dispatching task " << *task_to_dispatch
                      << " to worker " << worker_id_to_dispatch << std::endl;

            ssize_t bytes_written = write(worker_fd, serialized_task.c_str(), serialized_task.length());
            if (bytes_written == -1) {
                std::cerr << "QueueManager: Error writing task to worker " << worker_id_to_dispatch
                          << " FIFO: " << strerror(errno) << std::endl;
                // Re-enqueue task if dispatch failed and worker is still considered valid
                // Or mark worker as unavailable
                std::lock_guard<std::mutex> lock(m_worker_mutex);
                m_task_queue.enqueue(std::move(task_to_dispatch)); // Put task back
                // For now, simple re-add worker to available list to retry
                m_available_workers.push_back(worker_id_to_dispatch);
            } else if (static_cast<size_t>(bytes_written) != serialized_task.length()) {
                std::cerr << "QueueManager: Incomplete write to worker " << worker_id_to_dispatch
                          << " FIFO. Wrote " << bytes_written << " of " << serialized_task.length() << " bytes." << std::endl;
                std::lock_guard<std::mutex> lock(m_worker_mutex);
                m_task_queue.enqueue(std::move(task_to_dispatch)); // Put task back
                m_available_workers.push_back(worker_id_to_dispatch);
            } else {
                std::cout << "QueueManager: Task dispatched to " << worker_id_to_dispatch << " successfully." << std::endl;
                // Worker is now busy, will become available again when it finishes (future feature)
            }
        } else {
            std::cerr << "QueueManager: Failed to find FIFO for worker " << worker_id_to_dispatch << ". Task " << *task_to_dispatch << " lost." << std::endl;
            // Task is lost if worker FD is invalid. Could re-enqueue or log.
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50)); // Small delay to prevent busy-waiting
    }
    std::cout << "QueueManager: Task dispatch thread stopped." << std::endl;
}


void QueueManager::start() {
    m_running = true;
    // Start producer listener thread
    m_producer_listener_thread = std::thread(&QueueManager::listenForProducerTasks, this);

    // Start dispatching tasks in the main thread (or another thread if desired)
    dispatchTasks();
}

void QueueManager::stop() {
    if (m_running.exchange(false)) { // Atomically set to false and check previous value
        std::cout << "QueueManager: Stopping..." << std::endl;
        m_worker_available_cv.notify_all(); // Notify all waiting threads to wake up and check m_running

        if (m_producer_listener_thread.joinable()) {
            m_producer_listener_thread.join(); // Wait for producer listener to finish
        }
        std::cout << "QueueManager: Stopped." << std::endl;
    }
}