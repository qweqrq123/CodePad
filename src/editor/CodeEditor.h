#pragma once
#include <QPlainTextEdit>
class QListWidget;
class Highlighter;

class CodeEditor : public QPlainTextEdit {
public:
    explicit CodeEditor(QWidget *parent);
    void changeSize(int delta);
    enum Language { Plain, C, Cpp };
    void setLanguage(Language value);
    void suggest(bool manual);
    void insertSnippet(QString snippet, int replace = 0);
protected:
    void resizeEvent(QResizeEvent *) override;
    void keyPressEvent(QKeyEvent *) override;
    void wheelEvent(QWheelEvent *) override;
private:
    class Gutter;
    Gutter *gutter;
    Highlighter *highlighter;
    Language language = Cpp;
    QListWidget *choices = nullptr;
    int prefixLength = 0;
    void acceptChoice();
    void focusOutEvent(QFocusEvent *) override;
    void updateMetrics();
    void highlight();
};
