#pragma once
#include "files/FileManager.h"
#include <QMainWindow>
class CodeEditor;
class Terminal;
class QDockWidget;
class QVBoxLayout;
class QLabel;
class QComboBox;

class MainWindow : public QMainWindow {
public:
    MainWindow();
    bool openFile(const QString &path);
    bool saveTo(const QString &path);
protected:
    void closeEvent(QCloseEvent *) override;
    void resizeEvent(QResizeEvent *) override;
private:
    CodeEditor *editor;
    Terminal *terminal;
    QDockWidget *sidebar;
    QWidget *welcome;
    QVBoxLayout *recent;
    QAction *sidebarToggle = nullptr;
    bool eventFilter(QObject *,QEvent *) override;
    QList<QWidget *> secondary;
    void updateLayout();
    void updateRecent(bool remember);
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
