#ifndef PRODUCER_H
#define PRODUCER_H

#include <string>    // For std::string
#include <memory>    // For std::unique_ptr
#include "common/Task.h"     // For Task and derived classes
#include "common/IPCUtils.h" // For IPC utility functions
#include "common/SystemError.h" // For custom error handling

/**
 * @brief Defines the path for the FIFO used by producers to send tasks to the Queue Manager.
 */
const std::string PRODUCER_IN_FIFO_PATH = "/tmp/task_system_producer_in.fifo";

/**
 * @brief The Producer class is responsible for creating and sending tasks
 * to the Queue Manager via a named pipe.
 * It demonstrates C++17 features like structured bindings (implicitly in Task serialization)
 * and robust error handling.
 */
class Producer {
private:
    std::string m_producer_id; // Unique ID for this producer instance
    int m_fifo_fd;             // File descriptor for the producer-in FIFO

public:
    /**
     * @brief Constructs a Producer object.
     * @param id A unique identifier for this producer instance.
     * @throws SystemError if the FIFO cannot be opened for writing.
     */
    explicit Producer(const std::string& id);

    /**
     * @brief Destroys the Producer object, ensuring the FIFO is closed.
     */
    ~Producer();

    /**
     * @brief Sends a task to the Queue Manager.
     * The task is serialized and written to the designated FIFO.
     * @param task A unique_ptr to the Task object to send.
     * @throws SystemError if writing to the FIFO fails.
     */
    void sendTask(std::unique_ptr<Task> task);

private:
    // Private helper to open the FIFO, used in constructor
    void openProducerFifo();
};

#endif // PRODUCER_H