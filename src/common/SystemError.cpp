#include "SystemError.h"
#include <string.h> //For strerror

/**
* @brief Constructs a SystemError exception with a message and errorcode
* This constructor is useful for errors originating from POSIX system calls.
* @param message A descriptive error message.
* @param err_code The errno value (e.g., from `errno` global variable)
*/

SystemError::SystemError(const std::string& message,int err_code)
    : std::runtime_error(message +": "+strerror(err_code)){}