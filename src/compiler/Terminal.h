#pragma once
#include <QDockWidget>
#include <QProcess>
#include <QTemporaryDir>
#include <QStringDecoder>

class QPlainTextEdit;
class QLineEdit;
class QPushButton;
class Terminal : public QDockWidget {
public:
    enum Task { Check, Build, Run };
    explicit Terminal(QWidget *parent);
    ~Terminal() override;
    void start(Task task, QString code, QString path, bool cpp);
    void stop();
    QList<QAction *> commands;
    QAction *stopAction;
private:
    QProcess process;
    QTemporaryDir directory;
    QStringDecoder decoder{QStringDecoder::Utf8};
    QPlainTextEdit *output;
    QLineEdit *input;
    QPushButton *exportButton;
    QPushButton *send;
    QPushButton *eof;
    QString binary, workDir, suggested;
    Task task = Check;
    bool executing = false, stopped = false;
    int remaining = 0;
    void append(QString text);
    void drain();
    void finished(int code, QProcess::ExitStatus status);
    void idle();
    void saveBinary();
};
