#include "Terminal.h"
#include <QAction>
#include <QApplication>
#include <QFileDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QStandardPaths>
#include <QVBoxLayout>

Terminal::Terminal(QWidget *parent) : QDockWidget("Терминал",parent)
{
    setObjectName("terminal");
    setFeatures(DockWidgetClosable);
    auto panel = new QWidget;
    auto layout = new QVBoxLayout(panel);
    layout->setContentsMargins(18,6,18,8);
    layout->setSpacing(8);
    auto head = new QHBoxLayout;
    head->addWidget(new QLabel("Терминал"));
    head->addStretch();
    exportButton = new QPushButton("Сохранить программу…");
    exportButton->setEnabled(false);
    head->addWidget(exportButton);
    auto clear = new QPushButton("Очистить");
    head->addWidget(clear);
    auto close = new QPushButton("Скрыть");
    head->addWidget(close);
    layout->addLayout(head);
    setTitleBarWidget(new QWidget);
    output = new QPlainTextEdit;
    output->setObjectName("output");
    output->setReadOnly(true);
    output->setMaximumBlockCount(3000);
    output->setPlaceholderText("F7   Проверка     F9   Сборка     F5   Сборка и запуск");
    layout->addWidget(output);
    auto row = new QHBoxLayout;
    input = new QLineEdit;
    input->setPlaceholderText("Ввод программы · Enter для отправки");
    send = new QPushButton("Отправить");
    send->setObjectName("send");
    eof = new QPushButton("EOF");
    eof->setToolTip("Завершить ввод");
    row->addWidget(input);
    row->addWidget(send);
    row->addWidget(eof);
    layout->addLayout(row);
    setWidget(panel);
    setStyleSheet(R"(
        QDockWidget, QWidget { background:#212121; color:#d5d5d5; }
        QLabel { color:#eee; font-size:14px; font-weight:600; }
        QPlainTextEdit { background:#191919; color:#d5efe6; padding:7px; border:none;
            border-radius:12px; font:14px "Consolas", "DejaVu Sans Mono"; }
        QLineEdit { background:#303030; color:#fafafa; padding:9px 16px; border-radius:18px;
            border:1px solid #414141; font-size:14px; }
        QLineEdit:focus { border-color:#777; }
        QPushButton { background:transparent; color:#ccc; padding:6px 9px; border-radius:8px; font-size:13px; }
        QPushButton:hover { background:#383838; }
        QPushButton#send { background:#eee; color:#161616; border-radius:18px; padding:10px 15px; }
        QPushButton#send:disabled { background:#333; color:#999; }
        QPushButton:disabled, QLineEdit:disabled { color:#8e8e8e; }
    )");
    stopAction = new QAction("Стоп",this);
    stopAction->setShortcut(QKeySequence("Shift+F5"));
    connect(stopAction,&QAction::triggered,this,&Terminal::stop);
    connect(clear,&QPushButton::clicked,output,&QPlainTextEdit::clear);
    connect(close,&QPushButton::clicked,this,&Terminal::hide);
    connect(exportButton,&QPushButton::clicked,this,&Terminal::saveBinary);
    connect(input,&QLineEdit::returnPressed,send,&QPushButton::click);
    connect(send,&QPushButton::clicked,this,[this]{
        const QString line = input->text()+"\n";
        if (process.write(line.toUtf8()) < 0) return;
        append("› "+line);
        input->clear();
        input->setFocus();
    });
    connect(eof,&QPushButton::clicked,this,[this]{
        process.closeWriteChannel();
        input->setEnabled(false);
        send->setEnabled(false);
        eof->setEnabled(false);
    });
    process.setProcessChannelMode(QProcess::MergedChannels);
    connect(&process,&QProcess::readyReadStandardOutput,this,&Terminal::drain);
    connect(&process,&QProcess::finished,this,&Terminal::finished);
    connect(&process,&QProcess::errorOccurred,this,[this](QProcess::ProcessError error){
        if (error == QProcess::FailedToStart) {
            append("Не удалось запустить процесс. "+process.errorString()+"\n");
            idle();
        }
    });
    connect(&process,&QProcess::started,this,[this]{
        if (stopped) { process.kill(); return; }
        if (!executing) return;
        input->setEnabled(true);
        send->setEnabled(true);
        eof->setEnabled(true);
        input->setFocus();
    });
    idle();
}

Terminal::~Terminal()
{
    process.disconnect(this);
    if (process.state() != QProcess::NotRunning) {
        process.kill();
        process.waitForFinished(3000);
    }
}

void Terminal::idle()
{
    for (auto action : commands) action->setEnabled(true);
    stopAction->setEnabled(false);
    input->clear();
    input->setEnabled(false);
    send->setEnabled(false);
    eof->setEnabled(false);
    executing = false;
}

void Terminal::append(QString text)
{
    QTextCursor cursor(output->document());
    cursor.movePosition(QTextCursor::End);
    cursor.insertText(text);
    output->setTextCursor(cursor);
}

void Terminal::drain()
{
    auto bytes = process.readAllStandardOutput();
    if (remaining <= 0) return;
    if (bytes.size() > remaining) bytes.truncate(remaining);
    remaining -= bytes.size();
    append(decoder.decode(bytes));
    if (remaining == 0) {
        append("\nДостигнут предел вывода (1 МиБ).\n");
        stop();
    }
}

void Terminal::start(Task request, QString code, QString path, bool cpp)
{
    if (process.state() != QProcess::NotRunning) return;
    show();
    output->clear();
    exportButton->setEnabled(false);
    task = request;
    stopped = false;
    executing = false;
    remaining = 1024*1024;
    decoder = QStringDecoder(QStringDecoder::Utf8);
    if (!directory.isValid()) {
        append("Не удалось создать временную папку.");
        return;
    }
    const QString tool = cpp ? "g++" : "gcc";
    const QString bin = QApplication::applicationDirPath()+"/mingw/bin";
    auto compiler = QStandardPaths::findExecutable(tool,{bin});
    if (compiler.isEmpty()) compiler = QStandardPaths::findExecutable(tool);
    if (compiler.isEmpty()) {
        append("Компилятор "+tool+" не найден. Распакуйте версию с MinGW или добавьте каталог bin компилятора в PATH.");
        return;
    }
    auto env = QProcessEnvironment::systemEnvironment();
    env.insert("PATH",QFileInfo(compiler).absolutePath()+QDir::listSeparator()+env.value("PATH"));
    process.setProcessEnvironment(env);
    workDir = path.isEmpty() ? directory.path() : QFileInfo(path).absolutePath();
    suggested = path.isEmpty() ? "main" : QFileInfo(path).completeBaseName();
    binary = "program";
#ifdef Q_OS_WIN
    binary += ".exe";
    suggested += ".exe";
#endif
    const QString source = cpp ? "main.cpp" : "main.c";
    QSaveFile file(directory.filePath(source));
    const auto bytes = code.toUtf8();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit()) {
        append("Ошибка записи. "+file.errorString());
        return;
    }
    QStringList args{cpp ? "-std=c++20" : "-std=c17","-Wall","-Wextra","-fdiagnostics-color=never"};
    if (!path.isEmpty()) args << "-iquote" << workDir;
    if (task == Check) args << "-fsyntax-only";
    else {
        args << "-o" << binary;
#ifdef Q_OS_WIN
        args << "-static";
#endif
    }
    args << source;
    for (auto action : commands) action->setEnabled(false);
    stopAction->setEnabled(true);
    append((task == Check ? QString("Проверка") : QString("Сборка"))+
           (cpp ? " · C++20" : " · C17")+" · "+(path.isEmpty() ? source : QFileInfo(path).fileName())+"\n");
    process.setWorkingDirectory(directory.path());
    process.start(compiler,args);
}

void Terminal::finished(int code, QProcess::ExitStatus status)
{
    drain();
    if (stopped) append("\nОстановлено.\n");
    else if (executing) {
        append(status == QProcess::CrashExit ? "\nПрограмма аварийно завершилась.\n" :
               QString("\nПрограмма завершена · код %1\n").arg(code));
    } else if (code != 0 || status == QProcess::CrashExit) {
        append("Компиляция завершилась с ошибкой.\n");
    } else if (task == Check) append("Проверка завершена без ошибок.\n");
    else {
        append("Сборка завершена.\n");
        exportButton->setEnabled(true);
        if (task == Run) {
            executing = true;
            append("Запуск программы\n\n");
            decoder = QStringDecoder(QStringDecoder::Utf8);
            process.setWorkingDirectory(workDir);
            process.start(directory.filePath(binary),QStringList{});
            return;
        }
    }
    idle();
}

void Terminal::stop()
{
    if (process.state() == QProcess::NotRunning) return;
    stopped = true;
    process.kill();
}

void Terminal::saveBinary()
{
    auto name = QFileDialog::getSaveFileName(this,"Сохранить программу",suggested);
    if (name.isEmpty()) return;
    QFile source(directory.filePath(binary));
    QSaveFile target(name);
    if (!source.open(QIODevice::ReadOnly) || !target.open(QIODevice::WriteOnly) ||
        target.write(source.readAll()) != source.size() || !target.commit()) {
        append("\nНе удалось сохранить программу.\n");
        return;
    }
    QFile::setPermissions(name,source.permissions());
    append("\nСохранено в "+name+"\n");
}
