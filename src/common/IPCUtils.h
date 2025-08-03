#ifndef IPC_UTILS_H
#define IPC_UTILS_H

#include <string>
#include <stdexcept> // For std::runtime_error
#include <fcntl.h>   //For open, O_RDONLY, O_WRONLY , O_CREAT
#include <sys/stat.h> //For mkfifo, S_IRUSR, S_IWUSR (pipe)
#include <unistd.h>   // For close
#include <errno.h>    //For errno

#include "SystemError.h"  //Custom exception for system errors

namespace IPCUtils{
    //Default Permissions for FIFOs [pipes] (read/write for owner)
    const mode_t FIFO_PERMS= S_IRUSR | S_IWUSR;

    /**
    * @brief Creates a named pipe (FIFO) at a specified path
    * If FIFO is already exist then do nothing unless force_recreate is true
    * @param fifo_path The path where pipe to be created
    * @param force_recreate If true, removes existing pipe and create a new one
    * @throws SystemError if mkfifo fails.
    */

    void create_fifo(const std::string& fifo_path,bool force_recreate=false);

    /**
    * @brief Open a named pipe (FIFO) for reading 
    * @param fifo_path the path of the FIFO to open.
    * @param non_blocking If true, opens the FIFO in non-blocking mode (O_NONBLOCK)
    * @return A file descriptor for the opened FIFO
    * @throws A SystemError if open fails
    */

    int open_fifo_read(const std::string& fifo_path,bool non_blocking=false);

    /**
    * @brief Open a named pipe (FIFO) for writing 
    * @param fifo_path The path of the FIFO to open
    * @param non_blocking if true, opens the FIFO in non-blocking mode (O_NONBLOCK)
    * @return A file descriptor for opened FIFO
    * @throws A SyetemError if open fails
    */

    int open_fifo_write(const std::string& fifo_path,bool non_blocking=false);

    /**
    * @brief Closes a file descriptor
    * @param fd the file descriptor to close
    * @throws SystemError if close fails
    */

    void close_fd(int fd);

    /**
    * @brief Removes a named pipe (FIFO) from the filesystem
    * @param fifo_path The path of the FIFO to remove
    * @throws SystemError in unlink fails
    */

    void remove_fifo(const std::string& fifo_path);

} //namespace IPCUtils

#endif // IPC_UTILS_H