#ifndef ALERT_H
#define ALERT_H

#include <string>

// Alert class provides functionality to notify about file changes.
class Alert {
  public:
    // Notifies about changes in the specified file path.
    static void notifyChange(const std::string &filePath);
    static void notifyEvent(const std::string &eventType, const std::string &filePath);
};

#endif // ALERT_H
