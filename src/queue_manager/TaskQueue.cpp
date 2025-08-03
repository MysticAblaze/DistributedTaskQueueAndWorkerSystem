#include "TaskQueue.h"
#include <stdexcept>   // For std::runtime_error

//----TaskQueue Class Implementation----

void TaskQueue::enqueue(std::unique_ptr<Task> task){
    if(!task){
        // 
        return;
    }
    m_tasks.push(std::move(task));  //move unique_ptr in queue
}

std::unique_ptr<Task> TaskQueue::dequeue() {
    if(isEmpty()){
        throw std::runtime_error("Attempted to dequeue an empty queue");
    }
    std::unique_ptr<Task> task=std::move(m_tasks.front()); //move the unique_ptr out
    m_tasks.pop();
    return task;
}

bool TaskQueue::isEmpty() const{
    return m_tasks.empty();
}

size_t TaskQueue::size() const{
    return m_tasks.size();
}