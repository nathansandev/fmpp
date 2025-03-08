#ifndef ALERT_H
#define ALERT_H

#include <string>

class Alert {
public:
    static void notifyChange(const std::string &filePath);
};

#endif // ALERT_H
