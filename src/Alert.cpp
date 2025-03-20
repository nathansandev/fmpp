#include "Alert.hpp"
#include <iostream>

// Notifies about changes in the specified file path.
void Alert::notifyChange(const std::string &filePath) {
    std::cout << "ALERT: File changed -> " << filePath << std::endl;
}
