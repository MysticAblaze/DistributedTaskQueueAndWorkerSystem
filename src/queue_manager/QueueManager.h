#ifndef QUEUE_MANAGER_H
#define QUEUE_MANAGER_H

#include <string>
#include <vector>
#include <map>
#include <memory>    //for std::unique_ptr
#include <thread>    //for std::thread (for background listening)
#include <atomic>    //For std::atomic_bool
#include <mutex>     //For std::mutex ,std::unique_lock
#include <condition_variable> //For std::condition_variable

#include "TaskQueue.h"
#include "common/Task.h"
#include "common/IPCUtils.h"
#include "common/SystemError.h"  

/**
* @brief Defines path of pipe (FIFO) where producers send task
**/
const std::string PRODUCER_IN_FIFO_PATH = "/tmp/task_system_producer_in.fifo";

/**
* @brief define prefix for worker input fifo
* Each worker will have a fifo like /tmp/task_system_worker_in_N.fifo
**/
const std::string WORKER_IN_FIFO_PREFIX = "/tmp/task_system_worker_in_";

/**
* @brief The QueueManager class is responsible for managing the task queue,
* receiving tasks from producers, and dispatching them to workers.
* It uses named pipes for the IPC and demostrates basic multi-threading
* for listening to producer input.
**/

class QueueManager{
    private:
    TaskQueue m_task_queue;   //default constructor 
    int m_producer_in_fd;    // File descriptor for producer input FIFO
    std::map<std::string, int> m_worker_fds;  // Map of worker IDs to their pipe fd

    std::atomic_bool m_running; //flag to control main loop
    std::thread m_producer_listener_thread; // thread to listen for producer tasks

    // For managing worker availability and dispatching
    std::mutex m_worker_mutex;
    std::condition_variable m_worker_available_cv;
    std::vector<std::string> m_available_workers;   //List of worker IDs currently available

    // Private helper methods
    void createAndOpenProducerFifo();
    void listenForProducerTasks();
    void dispatchTasks();
    std::string getNextAvailableWorker();

    public:
    /**
    * @brief Constructs a QueueManager object.
    * @throws SystemError if pipe cannot be created or opened
    **/
    QueueManager();

    /**
    * @brief Destructor
    */
    ~QueueManager();

    /**
    * @brief Register a worker with queue manager
    * Creates pipe for a worker and opens it
    * @param worker_id The unique id of the worker
    * @throws SystmeError
    */
    void registerWorker(const std::string& worker_id);

    /**
    * @brief Unregester worker, closing and removing pipe
    * @param worker_id The unique id or worker
    **/
    void unregisterWorker(const std::string& worker_id);

    /**
    * @brief Start the Queue Manager main loop
    * This will start listening for producer task and dispatching them
    */
    void start();

    /**
    * @brief Stop the Queue Manager main loop and clean up.
    */
    void stop();
};

#endif //QUEUE_MANAGER_H
