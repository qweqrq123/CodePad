#include "FileManager.h"
#include <QFile>
#include <QSaveFile>
#include <QStringDecoder>

QString FileManager::read(const QString &path, QString &text, FileFormat &format)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return file.errorString();
    auto bytes = file.readAll();
    if (file.error() != QFileDevice::NoError)
        return file.errorString();

    QStringDecoder decoder(QStringDecoder::Utf8, QStringConverter::Flag::Stateless);
    QString decoded = decoder.decode(bytes);
    if (decoder.hasError() || decoded.contains(QChar::Null))
        return "Поддерживаются только текстовые файлы в кодировке UTF-8.";

    format = {bytes.startsWith("\xEF\xBB\xBF"), bytes.contains("\r\n")};
    text = decoded.replace("\r\n", "\n");
    return {};
}

QString FileManager::write(const QString &path, QString text, FileFormat format)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return file.errorString();
    if (format.crlf)
        text.replace("\n", "\r\n");
    auto bytes = text.toUtf8();
    if (format.bom)
        bytes.prepend("\xEF\xBB\xBF");
    if (file.write(bytes) != bytes.size() || !file.commit())
        return file.errorString();
    return {};
}
