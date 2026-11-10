#ifndef GODOTPP_ERROR_HPP
#define GODOTPP_ERROR_HPP

namespace godot {

// Error codes matching Godot's convention
enum Error {
    OK = 0,
    ERR_UNAVAILABLE = 1,
    ERR_UNCONFIGURED = 2,
    ERR_UNAUTHORIZED = 3,
    ERR_PARAMETER_RANGE_ERROR = 4,
    ERR_OUT_OF_MEMORY = 5,
    ERR_FILE_NOT_FOUND = 6,
    ERR_FILE_BAD_DRIVE = 7,
    ERR_FILE_BAD_PATH = 8,
    ERR_FILE_NO_PERMISSION = 9,
    ERR_FILE_ALREADY_IN_USE = 10,
    ERR_CANT_OPEN = 11,
    ERR_CANT_WRITE = 12,
    ERR_CANT_READ = 13,
    ERR_LOCKED = 14,
    ERR_TIMEOUT = 15,
    ERR_CANT_CREATE = 16,
    ERR_ALREADY_EXISTS = 17,
    ERR_INVALID_DATA = 18,
    ERR_DOES_NOT_EXIST = 19,
    ERR_COMPILATION_FAILED = 20,
    ERR_LINK_FAILED = 21,
    ERR_SCRIPT_FAILED = 22,
    ERR_CYCLIC_LINK = 23,
    ERR_SIMULATION_FAILED = 24,
    ERR_NOT_FOUND = 25,
    ERR_ALREADY_IN_USE = 26,
    ERR_METHOD_NOT_FOUND = 27,
    ERR_LINKED_OBJECT_FAILED = 28,
    ERR_INVALID_PARAMETER = 29,
    ERR_ALREADY_REFCOUNTED = 30,
    ERR_INVALID_OPERATION = 31,
    ERR_NO_RESOURCES = 32,
    ERR_NOT_SUPPORTED = 33,
    ERR_OUT_OF_ORDER = 34,
    ERR_INVALID_CONTEXT = 35,
    ERR_PARSE_ERROR = 36
};

inline const char* error_string(Error p_error) {
    switch (p_error) {
        case OK: return "OK";
        case ERR_UNAVAILABLE: return "Unavailable";
        case ERR_UNCONFIGURED: return "Unconfigured";
        case ERR_UNAUTHORIZED: return "Unauthorized";
        case ERR_PARAMETER_RANGE_ERROR: return "Parameter range error";
        case ERR_OUT_OF_MEMORY: return "Out of memory";
        case ERR_FILE_NOT_FOUND: return "File not found";
        case ERR_FILE_BAD_DRIVE: return "File bad drive";
        case ERR_FILE_BAD_PATH: return "File bad path";
        case ERR_FILE_NO_PERMISSION: return "File no permission";
        case ERR_FILE_ALREADY_IN_USE: return "File already in use";
        case ERR_CANT_OPEN: return "Can't open";
        case ERR_CANT_WRITE: return "Can't write";
        case ERR_CANT_READ: return "Can't read";
        case ERR_LOCKED: return "Locked";
        case ERR_TIMEOUT: return "Timeout";
        case ERR_CANT_CREATE: return "Can't create";
        case ERR_ALREADY_EXISTS: return "Already exists";
        case ERR_INVALID_DATA: return "Invalid data";
        case ERR_DOES_NOT_EXIST: return "Does not exist";
        case ERR_COMPILATION_FAILED: return "Compilation failed";
        case ERR_LINK_FAILED: return "Link failed";
        case ERR_SCRIPT_FAILED: return "Script failed";
        case ERR_CYCLIC_LINK: return "Cyclic link";
        case ERR_SIMULATION_FAILED: return "Simulation failed";
        case ERR_NOT_FOUND: return "Not found";
        case ERR_ALREADY_IN_USE: return "Already in use";
        case ERR_METHOD_NOT_FOUND: return "Method not found";
        case ERR_LINKED_OBJECT_FAILED: return "Linked object failed";
        case ERR_INVALID_PARAMETER: return "Invalid parameter";
        case ERR_ALREADY_REFCOUNTED: return "Already refcounted";
        case ERR_INVALID_OPERATION: return "Invalid operation";
        case ERR_NO_RESOURCES: return "No resources";
        case ERR_NOT_SUPPORTED: return "Not supported";
        case ERR_OUT_OF_ORDER: return "Out of order";
        case ERR_INVALID_CONTEXT: return "Invalid context";
        case ERR_PARSE_ERROR: return "Parse error";
        default: return "Unknown error";
    }
}

} // namespace godot

#endif // GODOTPP_ERROR_HPP
