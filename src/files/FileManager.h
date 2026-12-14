#pragma once
#include <QString>

struct FileFormat {
    bool bom = false;
    bool crlf = false;
};

namespace FileManager {
QString read(const QString &path, QString &text, FileFormat &format);
QString write(const QString &path, QString text, FileFormat format);
}
