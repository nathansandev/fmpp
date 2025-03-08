#include "Alert.hpp"
#include <iostream>

void Alert::notifyChange(const std::string &filePath) {
    std::cout << "ALERT: File changed -> " << filePath << std::endl;
}
