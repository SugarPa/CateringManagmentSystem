#include "EventLogger.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTextStream>

namespace {
void append_log(const QString& level, const QString& message) {
    const QString path = QDir(QCoreApplication::applicationDirPath()).filePath("catering_log.txt");
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) return;
    QTextStream stream(&file);
    stream << QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss")
           << " | " << level << " | " << message << '\n';
}
}

void EventLogger::write(const QString& action) {
    append_log("INFO", action);
}

void EventLogger::error(const QString& message) {
    append_log("ERROR", message);
}
