#include "syntax/Highlighter.h"
#include "CodeEditor.h"
#include <QKeyEvent>
#include <QPainter>
#include <QListWidget>
#include <QRegularExpression>
#include <QScrollBar>
#include <QTextBlock>

class CodeEditor::Gutter : public QWidget {
    CodeEditor *editor;
public:
    explicit Gutter(CodeEditor *e) : QWidget(e), editor(e) {}
    void paintEvent(QPaintEvent *event) override {
        QPainter p(this);
        p.setFont(editor->font());
        const int active = editor->textCursor().blockNumber();
        auto block = editor->firstVisibleBlock();
        while (block.isValid()) {
            auto rect = editor->blockBoundingGeometry(block).translated(editor->contentOffset());
            if (rect.top() > event->rect().bottom())
                break;
            p.setPen(block.blockNumber() == active ? QColor("#7be4c5") : QColor("#898989"));
            p.drawText(0, qRound(rect.top()), width()-16, editor->fontMetrics().height(),
                       Qt::AlignRight | Qt::AlignVCenter, QString::number(block.blockNumber()+1));
            block = block.next();
        }
    }
};

CodeEditor::CodeEditor(QWidget *parent) : QPlainTextEdit(parent), gutter(new Gutter(this))
{
    highlighter = new Highlighter(document());
    choices = new QListWidget(viewport());
    choices->setFocusPolicy(Qt::NoFocus);
    choices->setStyleSheet(R"(
        QListWidget { background:#292929; color:#eeeeee; border:1px solid #484848;
                      font:14px "Segoe UI", "DejaVu Sans"; }
        QListWidget::item { padding:6px 10px; }
        QListWidget::item:selected { background:#276052; color:white; }
    )");
    choices->hide();
    connect(choices, &QListWidget::itemClicked, this, &CodeEditor::acceptChoice);
    connect(this, &CodeEditor::cursorPositionChanged, choices, &QWidget::hide);
    connect(this, &CodeEditor::textChanged, choices, &QWidget::hide);
    connect(verticalScrollBar(), &QScrollBar::valueChanged, choices, &QWidget::hide);
    connect(horizontalScrollBar(), &QScrollBar::valueChanged, choices, &QWidget::hide);
    setFrameShape(QFrame::NoFrame);
    setLineWrapMode(NoWrap);
    document()->setDocumentMargin(16);
    QFont font;
    font.setFamilies({"JetBrains Mono", "Consolas", "DejaVu Sans Mono", "Menlo"});
    font.setStyleHint(QFont::Monospace);
    setFont(font);
    changeSize(0);
    document()->setModified(false);
    connect(this, &QPlainTextEdit::blockCountChanged, this, &CodeEditor::updateMetrics);
    connect(this, &QPlainTextEdit::updateRequest, gutter, [this]{ gutter->update(); });
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, &CodeEditor::highlight);
    highlight();
}

void CodeEditor::highlight()
{
    QTextEdit::ExtraSelection line;
    line.cursor = textCursor();
    line.cursor.clearSelection();
    line.format.setBackground(QColor("#2b2b2b"));
    line.format.setProperty(QTextFormat::FullWidthSelection, true);
    setExtraSelections({line});
    gutter->update();
}

void CodeEditor::changeSize(int delta)
{
    auto f = font();
    f.setPointSize(delta ? qBound(8, f.pointSize()+delta, 48) : 13);
    setFont(f);
    setTabStopDistance(fontMetrics().horizontalAdvance(' ') * 4);
    updateMetrics();
}

void CodeEditor::updateMetrics()
{
    const int width = 34 + fontMetrics().horizontalAdvance(QString::number(blockCount()));
    if (viewportMargins().left() != width)
        setViewportMargins(width, 0, 0, 0);
    gutter->setGeometry(0, 0, width, viewport()->height());
    gutter->update();
}

void CodeEditor::resizeEvent(QResizeEvent *event)
{
    if (choices) choices->hide();
    QPlainTextEdit::resizeEvent(event);
    updateMetrics();
}

void CodeEditor::wheelEvent(QWheelEvent *event)
{
    if (event->modifiers() & Qt::ControlModifier && event->angleDelta().y()) {
        changeSize(event->angleDelta().y() > 0 ? 1 : -1);
        event->accept();
        return;
    }
    QPlainTextEdit::wheelEvent(event);
}

void CodeEditor::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Space && event->modifiers() == Qt::ControlModifier) {
        suggest(true);
        return;
    }
    const bool visible = choices->isVisible();
    if (visible && event->modifiers() == Qt::NoModifier) {
        int count = choices->count();
        switch (event->key()) {
        case Qt::Key_Escape: choices->hide(); return;
        case Qt::Key_Up:
        case Qt::Key_Down:
            choices->setCurrentRow((choices->currentRow() +
                (event->key() == Qt::Key_Down ? 1 : -1) + count) % count);
            return;
        case Qt::Key_Tab:
        case Qt::Key_Return:
        case Qt::Key_Enter: acceptChoice(); return;
        }
    }
    if (event->modifiers() == Qt::NoModifier) {
        if (event->key() == Qt::Key_Tab) {
            insertPlainText("    ");
            return;
        }
        if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
            auto cursor = textCursor();
            cursor.setPosition(cursor.selectionStart());
            const auto prefix = cursor.block().text().left(cursor.positionInBlock());
            int n = 0;
            while (n < prefix.size() && (prefix[n] == ' ' || prefix[n] == '\t'))
                ++n;
            auto indent = prefix.left(n);
            if (prefix.trimmed().endsWith('{'))
                indent += "    ";
            insertPlainText("\n" + indent);
            return;
        }
    }
    QPlainTextEdit::keyPressEvent(event);
    if ((visible && event->key() == Qt::Key_Backspace) ||
        (!event->text().isEmpty() && !(event->modifiers() & (Qt::ControlModifier | Qt::AltModifier))))
        suggest(false);
}

void CodeEditor::focusOutEvent(QFocusEvent *event)
{
    choices->hide();
    QPlainTextEdit::focusOutEvent(event);
}

void CodeEditor::setLanguage(Language value)
{
    language = value;
    highlighter->setLanguage(value);
    choices->hide();
}

void CodeEditor::suggest(bool manual)
{
    choices->hide();
    const auto cursor = textCursor();
    if (language == Plain || cursor.hasSelection()) return;
    const auto line = cursor.block().text();
    const auto before = line.left(cursor.positionInBlock());
    static const QRegularExpression token(R"((?:std::|#)?[a-zA-Z_]\w*$|std::$|#$)");
    const auto prefix = token.match(before).captured();
    prefixLength = prefix.size();
    if (!manual) {
        if (prefixLength < 2 && prefix != "#") return;
        if (before.contains("//") || before.count('"') % 2 || before.count('\'') % 2)
            return;
        auto next = line.mid(cursor.positionInBlock(),1);
        if (!next.isEmpty() && (next.front().isLetterOrNumber() || next == "_")) return;
    }

    struct Entry { QString key, description, body; };
    static const QList<Entry> common = {
        {"for","Цикл со счётчиком","for (int i = 0; i < 10; ++i) {\n    |\n}"},
        {"if","Условие","if (|) {\n    \n}"},
        {"else","Иначе","else {\n    |\n}"},
        {"while","Цикл с условием","while (|) {\n    \n}"},
        {"switch","Выбор","switch (|) {\n    case 0:\n        break;\n}"},
        {"return","Вернуть значение","return |;"},
        {"break","Выход из цикла","break;"},
        {"continue","Следующая итерация","continue;"},
        {"#include","Подключить заголовок","#include <|>"},
        {"int","Целое число","int "}, {"double","Вещественное число","double "},
        {"char","Символ","char "}, {"float","Вещественное число","float "},
        {"void","Без значения","void "}, {"const","Константа","const "},
        {"struct","Структура","struct | {\n    \n};"}
    };
    static const QList<Entry> c = {
        {"printf","Вывод · stdio.h",R"(printf("|\n");)"},
        {"scanf","Ввод · stdio.h",R"(scanf("%d", &|);)"},
        {"puts","Вывод строки · stdio.h",R"(puts("|");)"},
        {"#include <stdio.h>","Ввод и вывод","#include <stdio.h>"},
        {"#include <stdlib.h>","Стандартная библиотека","#include <stdlib.h>"},
        {"main","Точка входа","int main(void)\n{\n    |\n    return 0;\n}"}
    };
    static const QList<Entry> cpp = {
        {"std::cout","Вывод · iostream",R"(std::cout << "|" << '\n';)"},
        {"std::cin","Ввод · iostream","std::cin >> |;"},
        {"std::cerr","Ошибки · iostream",R"(std::cerr << "|" << '\n';)"},
        {"std::endl","Новая строка","std::endl"},
        {"std::string","Строка · string","std::string "},
        {"std::vector","Массив · vector","std::vector<|> "},
        {"std::getline","Чтение строки","std::getline(std::cin, |);"},
        {"#include <iostream>","Ввод и вывод","#include <iostream>"},
        {"#include <vector>","Динамический массив","#include <vector>"},
        {"#include <string>","Строки","#include <string>"},
        {"main","Точка входа","int main()\n{\n    |\n    return 0;\n}"},
        {"class","Класс","class | {\npublic:\n    \n};"},
        {"auto","Автоматический тип","auto "}, {"bool","Логический тип","bool "}
    };
    choices->clear();
    auto add = [&](const QList<Entry> &entries) {
        for (const auto &item : entries) {
            if (!item.key.startsWith(prefix) && !item.key.startsWith("std::"+prefix)
                && !item.key.startsWith("#"+prefix)) continue;
            if (!manual && prefix == item.body.trimmed()) continue;
            auto row = new QListWidgetItem(item.key+"     "+item.description, choices);
            row->setData(Qt::UserRole,item.body);
        }
    };
    add(language == C ? c : cpp);
    add(common);
    if (!choices->count()) return;
    choices->setCurrentRow(0);
    const auto rect = cursorRect();
    const int below = viewport()->height()-rect.bottom()-4;
    int height = choices->sizeHintForRow(0)*qMin(6,choices->count())+4;
    const bool above = below < height && rect.top() > below;
    height = qMin(height, above ? rect.top()-3 : below);
    if (height < 25) return;
    int width = qMin(viewport()->width(),qMax(320,choices->sizeHintForColumn(0)+32));
    choices->setGeometry(qMin(rect.left(),viewport()->width()-width),
                         above ? rect.top()-height-3 : rect.bottom()+4,width,height);
    choices->show();
    choices->raise();
}

void CodeEditor::acceptChoice()
{
    if (auto item = choices->currentItem())
        insertSnippet(item->data(Qt::UserRole).toString(), prefixLength);
}

void CodeEditor::insertSnippet(QString snippet, int replace)
{
    choices->hide();
    auto cursor = textCursor();
    cursor.movePosition(QTextCursor::Left,QTextCursor::KeepAnchor,replace);
    const auto line = cursor.block().text();
    int indent = 0;
    while (indent < line.size() && line[indent].isSpace()) ++indent;
    snippet.replace("\n","\n"+line.left(indent));
    int offset = snippet.indexOf('|');
    if (offset >= 0) snippet.remove(offset,1);
    const int start = cursor.selectionStart();
    cursor.beginEditBlock();
    cursor.insertText(snippet);
    cursor.endEditBlock();
    if (offset >= 0) cursor.setPosition(start+offset);
    setTextCursor(cursor);
    ensureCursorVisible();
}
