#include "Producer.h"
#include <iostream>
#include <unistd.h>  //For write , close
#include <string.h>  //For strlen

//------Producer Class Implementation------------

Producer::Producer(const std::string& id):m_producer_id(id),m_fifo_fd(-1){
    std::cout<<"Producer:"<<m_producer_id<<"Initializing..."<<std::endl;
    openProducerFifo(); //Attempt to create pipe during object creation
}

Producer::~Producer(){
    std::cout<<"Producer"<<m_producer_id<<"Shutting down"<<std::endl;
    //e.what() return type of exception occured eg: Permission Denied etc
    try{
        IPCUtils::close_fd(m_fifo_fd);
    }
    catch(const SystemError& e){
        std::cerr<<"Producer"<<m_producer_id<<": Error closing pipe :"<<e.what()<<std::endl;
    }
}

void Producer::openProducerFifo(){
    //open pipe for writing
    //This call will block untill a reader (Queue Manager) opens the other end.
    //Pipe is created by QueueManager
    try{
        m_fifo_fd=IPCUtils::open_fifo_write(PRODUCER_IN_FIFO_PATH);
        std::cout<<"Producer"<<m_producer_id<<": Connected to Queue Manager pipe"<<std::endl;
    }
    catch(const SystemError& e){
        std::cerr<<"Producer"<<m_producer_id<<" Failed to open producer pipe"<<e.what()<<std::endl;
        throw; // rethrows the current exception
    }
}

void Producer::sendTask(std::unique_ptr<Task> task){
    if(!task){
        std::cerr<<"Producer:"<<m_producer_id<<" Attempted to send a null input"<<std::endl;
        return;
    }
    std::string serialized_task = task->serialize();
    serialized_task+="\n";

    std::cout<<"Producer:"<<m_producer_id<<" : send task "<<*task<<" serialized"<<std::endl;

    //Write serialized task to pipe
    ssize_t bytes_written=write(m_fifo_fd,serialized_task.c_str(),serialized_task.length());
    if(bytes_written == -1){
        throw("Failed to write task to pipe at"+PRODUCER_IN_FIFO_PATH,errno);
    }
    if(static_cast<size_t> (bytes_written) != serialized_task.length() ){
        std::cerr<<"Warning: Producer :"<<m_producer_id<<" written incomplete to pipe"<<std::endl;
    }
    std::cout<<"Producer "<<m_producer_id<<" : Task written successfully"<<std::endl;
}