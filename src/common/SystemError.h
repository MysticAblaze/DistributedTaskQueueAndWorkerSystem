#ifndef SYSTEM_ERROR_H
#define SYSTEM_ERROR_H

#include <stdexcept> //For std::runtime_error
#include <string>    //For std::string

/**
 * @brief Custom exception class for system level errors (eg. file operations, IPC etc)
 * Inherits from std::runtime_error
 */
class SystemError : public std::runtime_error{
public:
    /**
     * @brief contructs a SystemError exception
     * @param message A descriptive error message
     * @info use explicit keyword to avoide any implicit conversion
     */
    explicit SystemError(const std::string& message): std::runtime_error(message){}

    /**
     * @brief Construct a SystemError exception witha message and error code
     * @param message A descriptive error message
     * @param err_code The error value (eg. from errno global variable)
     */

    SystemError(const std::string& message, int err_code);

};

#endif //SYSTEM_ERROR_H