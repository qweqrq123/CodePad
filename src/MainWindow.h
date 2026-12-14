#pragma once
#include "files/FileManager.h"
#include <QMainWindow>
class CodeEditor;
class Terminal;
class QLabel;
class QComboBox;

class MainWindow : public QMainWindow {
public:
    MainWindow();
    bool openFile(const QString &path);
    bool saveTo(const QString &path);
protected:
    void closeEvent(QCloseEvent *) override;
private:
    CodeEditor *editor;
    Terminal *terminal;
    QLabel *position;
    QLabel *filename;
    QLabel *state;
    QString currentPath;
    QComboBox *language;
    void detectLanguage();
    FileFormat format;
    void setupActions();
    void refresh();
    bool confirmChanges();
    bool save(bool choosePath = false);
};
