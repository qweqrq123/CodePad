#include "MainWindow.h"
#include "compiler/Terminal.h"
#include "editor/CodeEditor.h"
#include <QAbstractButton>
#include <QCloseEvent>
#include <QFileDialog>
#include <QLabel>
#include <QMenuBar>
#include <QComboBox>
#include <QToolButton>
#include <QMessageBox>
#include <QPainter>
#include <QSettings>
#include <QStatusBar>
#include <QToolBar>

namespace {
const QString filters = "Все файлы (*);;Исходный код (*.c *.cpp *.h *.hpp *.py *.js *.html *.css *.json);;Текст (*.txt)";

QIcon symbol(QString name)
{
    QPixmap pix(96,96);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(4,4);
    p.setPen(QPen(QColor("#d2d9ec"),1.7,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    if (name == "logo") {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#7665ee"));
        p.drawRoundedRect(QRectF(0,0,24,24),6,6);
        p.setPen(QPen(Qt::white,2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        p.drawPolyline(QPolygon{{8,8},{4,12},{8,16}});
        p.drawPolyline(QPolygon{{16,8},{20,12},{16,16}});
        p.drawLine(13,6,11,18);
    } else if (name == "new") {
        p.drawLine(5,12,19,12);
        p.drawLine(12,5,12,19);
    } else if (name == "open") {
        p.drawPolyline(QPolygon{{3,19},{3,5},{9,5},{12,8},{20,8},{20,11}});
        p.drawPolygon(QPolygon{{3,19},{6,11},{22,11},{19,19}});
    } else if (name == "save") {
        p.drawPolygon(QPolygon{{4,4},{16,4},{20,8},{20,20},{4,20}});
        p.drawPolyline(QPolygon{{8,4},{8,10},{15,10},{15,4}});
        p.drawRect(8,14,8,6);
    } else {
        if (name == "redo") {
            p.translate(24,0);
            p.scale(-1,1);
        }
        p.drawPolyline(QPolygon{{9,5},{4,10},{9,15}});
        p.drawLine(4,10,12,10);
        p.drawArc(4,10,16,16,0,90*16);
    }
    return QIcon(pix);
}
}

MainWindow::MainWindow()
    : editor(new CodeEditor(this)), position(new QLabel), filename(new QLabel), state(new QLabel)
{
    setWindowIcon(symbol("logo"));
    resize(1100,720);
    setMinimumSize(550,340);
    setCentralWidget(editor);
    setStyleSheet(R"(
        QMainWindow, QPlainTextEdit { background:#171c28; color:#e4e9f5; }
        QPlainTextEdit { selection-background-color:#494d94; }
        QMenuBar, QMenu, QToolBar, QStatusBar { background:#202636; color:#dee4f4; font-size:14px; }
        QMenuBar::item { padding:7px 12px; }
        QMenuBar::item:selected, QMenu::item:selected, QToolButton:hover { background:#35405a; }
        QMenu::item { padding:7px 30px 7px 15px; }
        QToolBar { padding:6px; border:0; border-top:1px solid #30384a; spacing:5px; }
        QToolButton { color:#e4e9f5; padding:6px 9px; border-radius:5px; font-size:14px; }
        QToolButton#saveButton { background:#6554d9; color:white; }
        QToolButton#saveButton:hover { background:#7868eb; }
        QToolBar::separator { width:1px; margin:5px; background:#394155; }
        QStatusBar::item { border:0; }
        QStatusBar QLabel { padding:5px 10px; font-size:13px; color:#b9c5db; }
        QStatusBar QLabel#state { color:#82e2c6; }
    )");
    language = new QComboBox(this);
    language->addItems({"Текст","C","C++"});
    language->setCurrentIndex(CodeEditor::Cpp);
    language->setToolTip("Язык подсказок · Ctrl+Пробел");
    language->setStyleSheet("QComboBox { background:#323d55; color:white; padding:3px 8px; }");
    connect(language, &QComboBox::currentIndexChanged, this, [this](int index){
        editor->setLanguage(static_cast<CodeEditor::Language>(index));
    });
    connect(language, &QComboBox::activated, editor, [this]{ editor->setFocus(); });
    terminal = new Terminal(this);
    addDockWidget(Qt::BottomDockWidgetArea,terminal);
    terminal->hide();
    setupActions();
    state->setObjectName("state");
    statusBar()->addWidget(state);
    statusBar()->addWidget(filename,1);
    statusBar()->addPermanentWidget(position);
    statusBar()->addPermanentWidget(language);
    statusBar()->addPermanentWidget(new QLabel("UTF-8"));
    connect(editor, &CodeEditor::cursorPositionChanged, this, [this]{
        const auto cursor = editor->textCursor();
        position->setText(QString("Стр. %1    Столб. %2").arg(cursor.blockNumber()+1)
                          .arg(cursor.positionInBlock()+1));
    });
    position->setText("Стр. 1    Столб. 1");
    connect(editor, &CodeEditor::modificationChanged, this, &MainWindow::refresh);
    QSettings settings;
    restoreGeometry(settings.value("geometry").toByteArray());
    refresh();
    editor->setFocus();
}

void MainWindow::setupActions()
{
    auto file = menuBar()->addMenu("Файл");
    auto edit = menuBar()->addMenu("Правка");
    auto view = menuBar()->addMenu("Вид");
    auto build = menuBar()->addMenu("Сборка");
    auto help = menuBar()->addMenu("Справка");
    auto bar = addToolBar("Инструменты");
    bar->setMovable(false);
    bar->setContextMenuPolicy(Qt::PreventContextMenu);
    bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    bar->setIconSize({19,19});
    auto action = [this](QMenu *menu, QString title, QKeySequence keys, auto handler) {
        auto a = menu->addAction(title);
        a->setShortcut(keys);
        connect(a, &QAction::triggered, this, handler);
        return a;
    };
    auto button = [bar](QAction *a, QString name) {
        a->setIcon(symbol(name));
        bar->addAction(a);
        bar->widgetForAction(a)->setObjectName(name+"Button");
    };
    button(action(file,"Создать",QKeySequence::New,[this]{
        if (!confirmChanges()) return;
        currentPath.clear();
        format = {};
        editor->clear();
        refresh();
    }),"new");
    auto templates = file->addMenu("Шаблоны");
    auto picker = new QToolButton(bar);
    picker->setText("Шаблоны");
    picker->setPopupMode(QToolButton::InstantPopup);
    picker->setMenu(templates);
    picker->setStyleSheet("QToolButton { padding-right:19px; }");
    bar->addWidget(picker);
    auto addTemplate = [&](CodeEditor::Language mode, bool hello) {
        const bool cpp = mode == CodeEditor::Cpp;
        const QString label = cpp ? "C++" : "C";
        auto a = templates->addAction(label + (hello ? "   ·   Привет, мир!" : "   ·   Пустой main"));
        a->setObjectName((cpp ? QString("cpp") : QString("c")) + (hello ? "Hello" : "Main"));
        connect(a,&QAction::triggered,this,[this,mode,cpp,hello]{
            if (!confirmChanges()) return;
            currentPath.clear();
            format = {};
            editor->clear();
            language->setCurrentIndex(mode);
            QString code = cpp ? "#include <iostream>\n\nint main()\n{\n    "
                               : "#include <stdio.h>\n\nint main(void)\n{\n    ";
            if (hello)
                code += cpp ? "std::cout << \"Привет, мир!\" << '\\n';" : "printf(\"Привет, мир!\\n\");";
            editor->insertSnippet(code+"|\n    return 0;\n}\n");
            editor->setFocus();
            refresh();
        });
    };
    for (auto mode : {CodeEditor::C,CodeEditor::Cpp}) {
        if (mode == CodeEditor::Cpp) templates->addSeparator();
        addTemplate(mode,false);
        addTemplate(mode,true);
    }
    button(action(file,"Открыть",QKeySequence::Open,[this]{
        auto path = QFileDialog::getOpenFileName(this,"Открыть файл",currentPath,filters);
        if (!path.isEmpty()) openFile(path);
    }),"open");
    button(action(file,"Сохранить",QKeySequence::Save,[this]{ save(); }),"save");
    action(file,"Сохранить как…",QKeySequence("Ctrl+Shift+S"),[this]{ save(true); });
    file->addSeparator();
    action(file,"Выход",QKeySequence("Ctrl+Q"),[this]{ close(); });
    bar->addSeparator();
    auto undo = action(edit,"Отменить",QKeySequence::Undo,[this]{ editor->undo(); });
    auto redo = action(edit,"Повторить",QKeySequence("Ctrl+Y"),[this]{ editor->redo(); });
    redo->setShortcuts({QKeySequence("Ctrl+Y"),QKeySequence("Ctrl+Shift+Z")});
    undo->setEnabled(false);
    redo->setEnabled(false);
    connect(editor,&CodeEditor::undoAvailable,undo,&QAction::setEnabled);
    connect(editor,&CodeEditor::redoAvailable,redo,&QAction::setEnabled);
    auto addCommand = [&](QString label, QString key, Terminal::Task task) {
        auto a = action(build,label,QKeySequence(key),[this,task]{
            if (language->currentIndex() == CodeEditor::Plain) {
                statusBar()->showMessage("Выберите C или C++ в нижней панели.",5000);
                return;
            }
            terminal->start(task,editor->toPlainText(),currentPath,language->currentIndex()==CodeEditor::Cpp);
            resizeDocks({terminal},{qMin(255,height()/2)},Qt::Vertical);
        });
        a->setToolTip(label+" ("+key+")");
        terminal->commands << a;
        bar->addAction(a);
        return a;
    };
    addCommand("Проверить","F7",Terminal::Check);
    addCommand("Собрать","F9",Terminal::Build);
    auto run = addCommand("▶  Запустить","F5",Terminal::Run);
    bar->widgetForAction(run)->setStyleSheet("QToolButton {background:#207660;color:white;} QToolButton:hover {background:#278e73;}");
    build->addAction(terminal->stopAction);
    bar->addAction(terminal->stopAction);
    auto toggle = terminal->toggleViewAction();
    toggle->setShortcut(QKeySequence("Ctrl+J"));
    view->addAction(toggle);
    bar->addSeparator();
    button(undo,"undo");
    button(redo,"redo");
    edit->addSeparator();
    action(edit,"Подсказки кода",QKeySequence("Ctrl+Space"),[this]{
        editor->setFocus();
        editor->suggest(true);
    });
    action(edit,"Вырезать",QKeySequence::Cut,[this]{ editor->cut(); });
    action(edit,"Копировать",QKeySequence::Copy,[this]{ editor->copy(); });
    action(edit,"Вставить",QKeySequence::Paste,[this]{ editor->paste(); });
    action(edit,"Выделить всё",QKeySequence::SelectAll,[this]{ editor->selectAll(); });
    auto plus = action(view,"Увеличить шрифт",QKeySequence::ZoomIn,[this]{ editor->changeSize(1); });
    plus->setShortcuts({QKeySequence("Ctrl++"),QKeySequence("Ctrl+=")});
    action(view,"Уменьшить шрифт",QKeySequence::ZoomOut,[this]{ editor->changeSize(-1); });
    action(view,"Сбросить масштаб",QKeySequence("Ctrl+0"),[this]{ editor->changeSize(0); });
    action(view,"Перенос строк",{},[this](bool on){
        editor->setLineWrapMode(on ? CodeEditor::WidgetWidth : CodeEditor::NoWrap);
    })->setCheckable(true);
    action(help,"Горячие клавиши",{},[this]{
        QStringList rows;
        for (auto menu : menuBar()->findChildren<QMenu *>())
            for (auto a : menu->actions())
                if (!a->shortcut().isEmpty())
                    rows << a->text()+"    "+a->shortcut().toString(QKeySequence::NativeText);
        QMessageBox::information(this,"Горячие клавиши",rows.join('\n'));
    });
    action(help,"О программе",{},[this]{
        QMessageBox::about(this,"О программе","CodePad 0.3.0\nРедактор исходного кода на C++ и Qt 6.");
    });
}

void MainWindow::refresh()
{
    const bool dirty = editor->document()->isModified();
    QString name = currentPath.isEmpty() ? "Без имени" : QFileInfo(currentPath).fileName();
    setWindowTitle((dirty ? "*" : "") + name + " — CodePad");
    filename->setTextFormat(Qt::PlainText);
    filename->setText(name);
    filename->setToolTip(currentPath);
    state->setText(dirty ? "●  Изменён" : "Готово");
}

bool MainWindow::openFile(const QString &path)
{
    if (!confirmChanges()) return false;
    QString text;
    FileFormat next;
    const auto error = FileManager::read(path,text,next);
    if (!error.isEmpty()) {
        QMessageBox::critical(this,"Не удалось открыть файл",error);
        return false;
    }
    currentPath = QFileInfo(path).absoluteFilePath();
    detectLanguage();
    format = next;
    editor->setPlainText(text);
    editor->document()->setModified(false);
    refresh();
    return true;
}

bool MainWindow::saveTo(const QString &path)
{
    QString text = editor->document()->toRawText();
    text.replace(QChar::ParagraphSeparator,'\n');
    const auto error = FileManager::write(path,text,format);
    if (!error.isEmpty()) {
        QMessageBox::critical(this,"Не удалось сохранить файл",error);
        return false;
    }
    currentPath = QFileInfo(path).absoluteFilePath();
    detectLanguage();
    editor->document()->setModified(false);
    refresh();
    return true;
}

void MainWindow::detectLanguage()
{
    const auto suffix = QFileInfo(currentPath).suffix();
    if (suffix == "c")
        language->setCurrentIndex(CodeEditor::C);
    else if (QStringList{"cpp","cxx","cc","hpp","hxx","hh"}.contains(suffix.toLower()) || suffix == "C")
        language->setCurrentIndex(CodeEditor::Cpp);
    else if (suffix.toLower() != "h")
        language->setCurrentIndex(CodeEditor::Plain);
    else if (language->currentIndex() == CodeEditor::Plain)
        language->setCurrentIndex(CodeEditor::Cpp);
}

bool MainWindow::save(bool choosePath)
{
    auto path = currentPath;
    const bool unnamed = path.isEmpty();
    if (unnamed && language->currentIndex() != CodeEditor::Plain)
        path = language->currentIndex() == CodeEditor::C ? "main.c" : "main.cpp";
    if (choosePath || unnamed)
        path = QFileDialog::getSaveFileName(this,"Сохранить как",path,filters);
    return !path.isEmpty() && saveTo(path);
}

bool MainWindow::confirmChanges()
{
    if (!editor->document()->isModified()) return true;
    QMessageBox box(QMessageBox::Question,"CodePad",
                    QString("Сохранить изменения в документе «%1»?").arg(filename->text()),
                    QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,this);
    box.setTextFormat(Qt::PlainText);
    box.button(QMessageBox::Save)->setText("Сохранить");
    box.button(QMessageBox::Discard)->setText("Не сохранять");
    box.button(QMessageBox::Cancel)->setText("Отмена");
    box.setDefaultButton(QMessageBox::Save);
    const auto answer = box.exec();
    return answer == QMessageBox::Discard || (answer == QMessageBox::Save && save());
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!confirmChanges()) {
        event->ignore();
        return;
    }
    terminal->stop();
    QSettings().setValue("geometry",saveGeometry());
    event->accept();
}
