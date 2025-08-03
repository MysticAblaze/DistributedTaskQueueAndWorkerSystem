#include "Worker.h"
#include <iostream>  // For std::cout, std::cerr
#include <unistd.h>  // For read, write, fork,exec,sleep,pipe; POSIX system call
#include <poll.h>    // For poll (to efficiently wait on FIFO)
#include <string.h>  // For strerror
#include <chrono>    // For std::chrono::milliseconds
#include <thread>    // For std::this_thread::sleep_for

Worker::Worker(const std::string& id)
    : m_worker_id(id), m_fifo_fd(-1) {
    std::cout << "Worker " << m_worker_id << ": Initializing..." << std::endl;
    openWorkerFifo(); // Attempt to open the FIFO during construction
}

Worker::~Worker() {
    std::cout << "Worker " << m_worker_id << ": Shutting down." << std::endl;
    try {
        IPCUtils::close_fd(m_fifo_fd); // Ensure the FIFO is closed
    } catch (const SystemError& e) {
        std::cerr << "Worker " << m_worker_id << ": Error closing FIFO: " << e.what() << std::endl;
    }
}

void Worker::openWorkerFifo() {
    std::string worker_fifo_path = WORKER_IN_FIFO_PREFIX + m_worker_id;
    // Attempt to open the FIFO for reading.
    // This call will block until a writer (Queue Manager) opens the other end.
    // Queue Manager is responsible for creating this FIFO.
    try {
        m_fifo_fd = IPCUtils::open_fifo_read(worker_fifo_path);
        std::cout << "Worker " << m_worker_id << ": Connected to Queue Manager via FIFO: " << worker_fifo_path << std::endl;
    } catch (const SystemError& e) {
        std::cerr << "Worker " << m_worker_id << ": Failed to open worker FIFO: " << e.what() << std::endl;
        throw; // Re-throw the exception to indicate construction failure
    }
}

void Worker::startListening(){
    char buffer[4096];
    std::string current_message_buffer;
    struct pollfd pfd;
    pfd.fd = m_fifo_fd;
    pfd.events = POLLIN; //Monitor For read events
    std::cout << "Worker " << m_worker_id << ": Listening for tasks..." << std::endl;

    while(true){
        //wait for 500 ms while seeing read events
        int ret = poll(&pfd,1,500);
        if(ret==-1){
            if (errno == EINTR) continue; // Interrupted by signal, retry
            std::cerr << "Worker " << m_worker_id << ": Poll error on FIFO: " << strerror(errno) << std::endl;
            break; // Exit on critical poll error
        }
        if(ret == 0){
            //Time out without any event
            continue;
        }
        //read() fills buffer[0] to buffer[bytes_read - 1]
        ssize_t bytes_read=read(m_fifo_fd,buffer,sizeof(buffer)-1);
        if(bytes_read== -1){
            if (errno == EAGAIN || errno == EWOULDBLOCK) {
                // No data available right now (shouldn't happen with poll, but good practice)
                continue;
            }
            std::cerr << "Worker " << m_worker_id << ": Error reading from FIFO: " << strerror(errno) << std::endl;
            break; // Exit on critical read error
        }

        if(bytes_read==0){
            //EOF
            std::cout << "Worker " << m_worker_id << ": Detected EOF on FIFO. Queue Manager likely shut down. Exiting." << std::endl;
            break; // Exit worker loop
        }

        buffer[bytes_read]='\0'; //null terminate read data
        current_message_buffer.append(buffer,bytes_read);
        size_t newline_pos;
        while ((newline_pos = current_message_buffer.find('\n')) != std::string::npos) {
            std::string task_str = current_message_buffer.substr(0, newline_pos);
            current_message_buffer.erase(0, newline_pos + 1); // Remove processed part

            if (task_str.empty()) continue; // Skip empty lines

            try {
                std::unique_ptr<Task> task = Task::deserialize(task_str);
                std::cout << "Worker " << m_worker_id << ": Received task: " << *task << std::endl;
                executeTask(std::move(task)); // Execute the task
            } catch (const std::exception& e) {
                std::cerr << "Worker " << m_worker_id << ": Error deserializing or executing task: " << e.what() << " (Raw: '" << task_str << "')" << std::endl;
            }
        }
    }
    std::cout << "Worker " << m_worker_id << ": Listening loop terminated." << std::endl;
}

void Worker::executeTask(std::unique_ptr<Task> task) {
    if (!task) {
        std::cerr << "Worker " << m_worker_id << ": Attempted to execute a null task." << std::endl;
        return;
    }
    std::cout << "Worker " << m_worker_id << ": Executing task ID: " << task->getId() << std::endl;
    // Simulate work
    std::this_thread::sleep_for(std::chrono::milliseconds(1000)); // Simulate 1 second of work

    std::string result = task->execute(); // Polymorphic call to execute
    std::cout << "Worker " << m_worker_id << ": Task ID " << task->getId() << " completed. Result: " << result << std::endl;

    // In a more advanced system, the worker would send this result back to the QueueManager
    // For now, we just print it.
}