#pragma once
#include <QString>

class EventLogger {
public:
    static void write(const QString& action);
    static void error(const QString& message);
};
