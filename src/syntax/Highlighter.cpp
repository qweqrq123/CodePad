#include "Highlighter.h"
#include <QRegularExpression>

void Highlighter::highlightBlock(const QString &text)
{
    setCurrentBlockState(0);
    if (language == CodeEditor::Plain) return;
    static const QColor comment("#899bb1"), literal("#a6e89c"), type("#64dcdd"),
        command("#dc9aff"), function("#ffda83"), number("#ffa673"), directive("#7bbaff");
    static const QRegularExpression tokens(
        R"rx(//.*|/\*|"(?:\\.|[^"\\])*"?|'(?:\\.|[^'\\])*'?|#\s*\w+|<[\w./+-]+>|\b(?:0[xX][\da-fA-F']+|0[bB][01']+|[\d']+(?:\.\d*)?(?:[eE][+-]?\d+)?)[uUlLfF]*|\b[A-Za-z_]\w*)rx");
    static const QSet<QString> types{"int","long","short","char","double","float","void",
        "bool","unsigned","signed","size_t","FILE","struct","enum","union","_Bool",
        "int32_t","int64_t","uint32_t","uint64_t"};
    static const QSet<QString> commands{"if","else","for","switch","case","return","break",
        "continue","while","do","default","goto","static","extern","const","sizeof","typedef",
        "inline","volatile","register","restrict","_Static_assert"};
    static const QSet<QString> cppCommands{"class","public","private","protected","template","typename",
        "namespace","using","new","delete","throw","catch","try","constexpr","virtual","override",
        "nullptr","this","operator","noexcept","static_cast","consteval","concept","requires"};
    static const QSet<QString> cppTypes{"auto","string","vector","array","map","set","pair","wstring",
        "wchar_t","unique_ptr","shared_ptr","string_view","optional"};
    int pos = 0;
    bool inComment = previousBlockState() == 1;
    bool include = false;
    while (pos < text.size() || inComment) {
        if (inComment) {
            int end = text.indexOf("*/",pos);
            setFormat(pos,end < 0 ? text.size()-pos : end+2-pos,comment);
            if (end < 0) { setCurrentBlockState(1); return; }
            pos = end+2;
            inComment = false;
            continue;
        }
        auto match = tokens.match(text,pos);
        if (!match.hasMatch()) break;
        QString word = match.captured();
        int start = match.capturedStart();
        pos = match.capturedEnd();
        const bool cpp = language == CodeEditor::Cpp;
        QColor color;
        if (word == "/*") {
            setFormat(start,2,comment);
            inComment = true;
            continue;
        }
        if (word.startsWith("//")) color = comment;
        else if (word.startsWith('#')) { color = directive; include = word.endsWith("include"); }
        else if (word.startsWith('<')) {
            if (!include) { pos = start+1; continue; }
            color = literal;
        }
        else if (word.startsWith('"') || word.startsWith('\'')) color = literal;
        else if (word.front().isDigit() || word=="true" || word=="false" || word=="NULL") color = number;
        else if (types.contains(word) || (cpp && cppTypes.contains(word))) color = type;
        else if (commands.contains(word) || (cpp && cppCommands.contains(word))) color = command;
        else if (cpp && word=="std") color = directive;
        else {
            int next = pos;
            while (next < text.size() && text[next].isSpace()) ++next;
            if ((next < text.size() && text[next]=='(') ||
                (cpp && (word=="cout" || word=="cin" || word=="cerr" || word=="endl")))
                color = function;
        }
        if (color.isValid()) setFormat(start,word.size(),color);
    }
}
