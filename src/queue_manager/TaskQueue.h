#ifndef TASK_QUEUE_H
#define TASK_QUEUE_H

#include <queue>
#include <memory>   //for std::unique_ptr
#include "common/Task.h" //For Task base class

/**
*@brief A TaskQueue class manages queue of tasks.
*Its a simple wrapper around std::queue<std::unique_ptr<Task>>.
*In multi threaded scenario it would require mutexes
**/
class TaskQueue{
    private:
    std::queue<std::unique_ptr<Task>> m_tasks;

    public:
    /**
    * @brief adds a task
    * @param task a unique_ptr to the task object to enqueue
    **/
    void enqueue(std::unique_ptr<Task> task);

    /**
    * @brief Removes and returns the task from the front of the queue.
    * @return A unique_ptr to the dequed task object.
    * @throws std::runtime_error if queue is empty.
    ***/
    std::unique_ptr<Task> dequeue();

    /**
    * @brief Checks if the queue is emoty
    * @return Returns true if empty else otherwise
    **/
    bool isEmpty() const;

    /**
    * @brief Returns number of tasks currently in the queue
    * @return The size of queue
    **/
    size_t size() const;
};

#endif //TASK_QUEUE_H