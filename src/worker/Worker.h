#ifndef WORKER_H
#define WORKER_H

#include <string>
#include <memory> //for std::unique_ptr

#include "common/Task.h"
#include "common/IPCUtils.h"
#include "common/SystemError.h"

/**
* @brief Defines the prefix for worker and input FIFO
* this must be same as prefix used by QueueManager
**/
const std::string WORKER_IN_FIFO_PREFIX = "/tmp/task_system_worker_in_";

/**
 * @brief The Worker class is responsible for receiving tasks from the Queue Manager
 * via its dedicated named pipe and executing them.
 * It demonstrates C++17 features like structured bindings (in Task deserialization)
 * and robust error handling.
 */
 class Worker{
    private:
    std::string m_worker_id;
    int m_fifo_fd;
    void openWorkerFifo(); //helper function for pipe

    public:
    /**
     * @brief Constructs a Worker object.
     * @param id A unique identifier for this worker instance.
     * @throws SystemError if the worker's FIFO cannot be opened for reading.
     */
    explicit Worker(const std::string& id);

    /**
     * @brief Destroys the Worker object, ensuring the FIFO is closed.
     */
    ~Worker();

    /**
     * @brief Starts the worker's main loop to continuously listen for and execute tasks.
     * This method will block until the worker is stopped.
     */
    void startListening();

    /**
     * @brief Executes a given task.
     * This method is called internally by startListening().
     * @param task A unique_ptr to the Task object to execute.
     */
    void executeTask(std::unique_ptr<Task> task);

 };
 #endif //WORKER_H