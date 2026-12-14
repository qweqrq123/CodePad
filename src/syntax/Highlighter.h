#pragma once
#include <QSyntaxHighlighter>
#include "editor/CodeEditor.h"

class Highlighter : public QSyntaxHighlighter {
public:
    explicit Highlighter(QTextDocument *document) : QSyntaxHighlighter(document) {}
    void setLanguage(CodeEditor::Language mode) {
        if (mode == language) return;
        language = mode;
        rehighlight();
    }
private:
    CodeEditor::Language language = CodeEditor::Cpp;
    void highlightBlock(const QString &text) override;
};
