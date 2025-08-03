#include "IPCUtils.h"
#include <iostream> // For debugging can be removed in prod

namespace IPCUtils{

    void create_fifo(const std::string& fifo_path,bool force_recreate){
        if (force_recreate){
            //Removed the pipe first. Ignore error if it does not exist
            unlink(fifo_path.c_str());
        }

        //Create fifo with specified permission
        if(mkfifo(fifo_path.c_str(), FIFO_PERMS)==-1){
            //If fifo already exist its not a error unless force recreation 
            if(errno != EEXIST || force_recreate){
                throw SystemError("Failed to create pipe "+fifo_path,errno);
            }
        }
        std::cout<< "INFO: FIFO created or already exist: " << fifo_path <<std::endl;
    }

    int open_fifo_read(const std::string& fifo_path, bool non_blocking){
        int flags=O_RDONLY;
        if(non_blocking){
            flags |= O_NONBLOCK;
        }

        int fd= open(fifo_path.c_str(),flags);
        if(fd==-1){
            throw SystemError("Failed to open FIFO for reading: "+fifo_path, errno);
        }
        std::cout<< "INFO: FIFO opened for reading: "<<fifo_path<<"(FD: "<<fd<<")"<<std::endl;
        return fd;
    }

    int open_fifo_write(const std::string& fifo_path, bool non_blocking){
        int flags=O_WRONLY;
        if(non_blocking){
            flags |= O_NONBLOCK;
        }

        int fd= open(fifo_path.c_str(),flags);

        if(fd==-1){
            throw SystemError("Failed to open FIFO for writing " + fifo_path, errno);
        }
        std::cout<< "INFO: FIFO opened for writing: "<<fifo_path<<"(FD:"<<fd<<")"<<std::endl;
        return fd;
    }

    void close_fd(int fd){
        if(fd != -1){
            if(close(fd) == -1){
                throw SystemError("Failed to close file descriptor " + std::to_string(fd),errno);
            }
            std::cout<< "INFO: File Descriptor "<< fd << "closed" <<std::endl;
        }
    }

    void remove_fifo(const std::string& fifo_path){
        if(unlink(fifo_path.c_str()) == -1){
            //Ignore ENOENT (NO such file or directory) if it does not exist
            if(errno != ENOENT){
                throw SystemError("Failed to remove FIFO " + fifo_path,errno);
            }
        }
        std::cout<< "INFO: FIFO removed (If existed): "<<fifo_path<< std::endl;
    }
} // namespace IPCUtils