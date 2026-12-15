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
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QMenu>

namespace {
const QString filters = "Все файлы (*);;Исходный код (*.c *.cpp *.h *.hpp *.py *.js *.html *.css *.json);;Текст (*.txt)";

QIcon symbol(QString name)
{
    QPixmap pix(96,96);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(4,4);
    p.setPen(QPen(QColor("#dadada"),1.7,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
    if (name == "logo") {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#10a37f"));
        p.drawRoundedRect(QRectF(0,0,24,24),6,6);
        p.setPen(QPen(Qt::white,2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        p.drawPolyline(QPolygon{{8,8},{4,12},{8,16}});
        p.drawPolyline(QPolygon{{16,8},{20,12},{16,16}});
        p.drawLine(13,6,11,18);
    } else if (name == "panel") {
        p.drawRoundedRect(QRectF(3,4,18,16),3,3);
        p.drawLine(9,4,9,20);
    } else if (name == "terminal") {
        p.drawRoundedRect(QRectF(2,4,20,16),3,3);
        p.drawPolyline(QPolygon{{6,9},{9,12},{6,15}});
        p.drawLine(12,15,17,15);
    } else if (name == "build") {
        p.drawPolygon(QPolygon{{3,7},{12,2},{21,7},{21,17},{12,22},{3,17}});
        p.drawPolyline(QPolygon{{3,7},{12,12},{21,7}});
        p.drawLine(12,12,12,22);
    } else if (name == "check") {
        p.drawEllipse(QPointF(12,12),9,9);
        p.drawPolyline(QPolygon{{8,12},{11,15},{16,9}});
    } else if (name == "play") {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#191919"));
        p.drawPolygon(QPolygon{{6,4},{20,12},{6,20}});
    } else if (name == "keys") {
        p.drawRoundedRect(QRectF(2,5,20,14),3,3);
        for (int x=6;x<20;x+=4) { p.drawPoint(x,9); p.drawPoint(x,12); }
        p.drawLine(8,15,16,15);
    } else if (name == "code") {
        p.drawPolyline(QPolygon{{8,7},{3,12},{8,17}});
        p.drawPolyline(QPolygon{{16,7},{21,12},{16,17}});
        p.drawLine(14,4,10,20);
    } else if (name == "file") {
        p.drawPolyline(QPolygon{{5,3},{14,3},{19,8},{19,21},{5,21},{5,3}});
        p.drawPolyline(QPolygon{{14,3},{14,8},{19,8}});
        p.drawLine(9,13,15,13);
        p.drawLine(9,17,13,17);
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
        QMainWindow, QPlainTextEdit { background:#212121; color:#f0f0f0; }
        QMainWindow::separator { width:1px; height:2px; background:#353535; }
        QMainWindow::separator:hover { background:#10a37f; }
        QPlainTextEdit { selection-background-color:#33665a; }
        #header { background:#212121; border-bottom:1px solid #333; }
        #sidebarContent, #brandArea { background:#171717; }
        #welcome { background:#212121; }
        QMenu { background:#2b2b2b; color:#eee; border:1px solid #464646; padding:5px; font-size:14px; }
        QMenu::item { padding:8px 26px 8px 12px; border-radius:6px; }
        QMenu::item:selected { background:#424242; }
        QMenu::item:disabled { color:#888; }
        QMenu::separator { height:1px; margin:4px; background:#444; }
        QToolButton, #welcome QPushButton {
            color:#ededed; border:none; font-size:14px; border-radius:9px; padding:8px;
            background:transparent;
        }
        QToolButton::menu-indicator { image:none; width:0px; }
        QToolButton:hover, QToolButton:checked { background:#323232; }
        QToolButton:disabled { color:#777; }
        QToolButton#brand { font-size:17px; font-weight:600; }
        #sidebarContent QToolButton { text-align:left; padding:10px; }
        #sidebarContent QToolButton:hover { background:#2b2b2b; }
        #sidebarContent QLabel { color:#9b9b9b; padding:10px 10px 5px; font-size:13px; }
        QToolButton#run { background:#f3f3f3; color:#171717; border-radius:17px; padding:8px 16px; font-weight:600; }
        QToolButton#run:hover { background:#d8d8d8; }
        QToolButton#stop { background:#5c302f; color:#ffb5ad; border-radius:17px; padding:8px 16px; }
        QLabel#document { color:#e7e7e7; font-size:14px; font-weight:600; }
        QLabel#hero { color:#f5f5f5; font-size:29px; font-weight:600; }
        QLabel#subtitle { color:#aaa; font-size:14px; }
        #welcome QPushButton { background:#2b2b2b; padding:12px 18px; border-radius:19px; border:1px solid #454545; }
        #welcome QPushButton:hover { background:#383838; }
        #welcome QPushButton#primary { background:#f2f2f2; color:#181818; font-weight:600; }
        #welcome QPushButton#primary:hover { background:#ddd; }
        QStatusBar { background:#212121; border-top:1px solid #343434; color:#bbb; }
        QStatusBar::item { border:0; }
        QStatusBar QLabel { padding:6px 12px; font-size:12px; color:#acacac; }
        QStatusBar QLabel#state { color:#7ddcbc; }
        QComboBox { background:#303030; color:#eee; border:none; padding:4px 10px; border-radius:6px; }
        QComboBox QAbstractItemView { background:#303030; color:white; selection-background-color:#386457; }
        QScrollBar:vertical { width:10px; background:transparent; }
        QScrollBar:horizontal { height:10px; background:transparent; }
        QScrollBar::handle { background:#545454; border-radius:4px; min-height:20px; min-width:20px; }
        QScrollBar::add-line, QScrollBar::sub-line { width:0; height:0; }
        QScrollBar::add-page, QScrollBar::sub-page { background:transparent; }
    )");
    language = new QComboBox(this);
    language->addItems({"Текст","C","C++"});
    language->setCurrentIndex(CodeEditor::Cpp);
    language->setToolTip("Язык подсказок · Ctrl+Пробел");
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
    statusBar()->setSizeGripEnabled(false);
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
    updateLayout();
    refresh();
    editor->setFocus();
}

void MainWindow::setupActions()
{
    auto menu = new QMenu(this);
    auto file = menu->addMenu("Файл");
    auto edit = menu->addMenu("Правка");
    auto view = menu->addMenu("Вид");
    auto build = menu->addMenu("Сборка");
    auto help = menu->addMenu("Справка");

    auto header = new QWidget;
    header->setObjectName("header");
    auto top = new QHBoxLayout(header);
    top->setContentsMargins(0,0,16,0);
    top->setSpacing(6);
    header->setFixedHeight(60);
    setMenuWidget(header);
    auto brandArea = new QWidget;
    brandArea->setObjectName("brandArea");
    auto brandRow = new QHBoxLayout(brandArea);
    brandRow->setContentsMargins(9,8,10,8);
    auto brand = new QToolButton;
    brand->setObjectName("brand");
    brand->setIcon(symbol("logo"));
    brand->setIconSize({25,25});
    brand->setText(" CodePad  ⌄");
    brand->setToolTip("Главное меню");
    brand->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    brand->setMenu(menu);
    brand->setPopupMode(QToolButton::InstantPopup);
    brandRow->addWidget(brand);
    brandRow->addStretch();
    auto collapse = new QToolButton;
    collapse->setObjectName("collapse");
    collapse->setIcon(symbol("panel"));
    collapse->setIconSize({20,20});
    collapse->setToolTip("Боковая панель · Ctrl+B");
    brandRow->addWidget(collapse);
    top->addWidget(brandArea);
    top->addSpacing(10);
    filename->setObjectName("document");
    filename->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    top->addWidget(filename,1);

    sidebar = new QDockWidget(this);
    sidebar->setObjectName("sidebar");
    sidebar->setFeatures(QDockWidget::NoDockWidgetFeatures);
    sidebar->setTitleBarWidget(new QWidget);
    sidebar->setFixedWidth(238);
    auto side = new QWidget;
    side->setObjectName("sidebarContent");
    auto nav = new QVBoxLayout(side);
    nav->setContentsMargins(10,12,10,12);
    nav->setSpacing(3);
    sidebar->setWidget(side);
    addDockWidget(Qt::LeftDockWidgetArea,sidebar);
    setCorner(Qt::BottomLeftCorner,Qt::LeftDockWidgetArea);
    auto sideButton = [nav](QAction *a,QString icon,QString text) {
        auto b = new QToolButton;
        b->setEnabled(a->isEnabled());
        connect(a,&QAction::changed,b,[a,b]{ b->setEnabled(a->isEnabled()); });
        if (!a->menu()) connect(b,&QToolButton::clicked,a,&QAction::trigger);
        b->setText("  "+text);
        b->setIcon(symbol(icon));
        b->setIconSize({19,19});
        b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        b->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        nav->addWidget(b);
        return b;
    };
    auto action = [this](QMenu *menu, QString title, QKeySequence keys, auto handler) {
        auto a = menu->addAction(title);
        a->setShortcut(keys);
        connect(a, &QAction::triggered, this, handler);
        return a;
    };
    auto create = action(file,"Создать",QKeySequence::New,[this]{
        if (!confirmChanges()) return;
        welcome->hide();
        editor->setFocus();
        currentPath.clear();
        updateRecent(false);
        format = {};
        editor->clear();
        refresh();
    });
    auto templates = file->addMenu("Шаблоны");
    auto addTemplate = [&](CodeEditor::Language mode, bool hello) {
        const bool cpp = mode == CodeEditor::Cpp;
        const QString label = cpp ? "C++" : "C";
        auto a = templates->addAction(label + (hello ? "   ·   Привет, мир!" : "   ·   Пустой main"));
        a->setObjectName((cpp ? QString("cpp") : QString("c")) + (hello ? "Hello" : "Main"));
        connect(a,&QAction::triggered,this,[this,mode,cpp,hello]{
            if (!confirmChanges()) return;
            currentPath.clear();
            updateRecent(false);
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
    auto open = action(file,"Открыть",QKeySequence::Open,[this]{
        auto path = QFileDialog::getOpenFileName(this,"Открыть файл",currentPath,filters);
        if (!path.isEmpty()) openFile(path);
    });
    auto saveAction = action(file,"Сохранить",QKeySequence::Save,[this]{ save(); });
    action(file,"Сохранить как…",QKeySequence("Ctrl+Shift+S"),[this]{ save(true); });
    file->addSeparator();
    action(file,"Выход",QKeySequence("Ctrl+Q"),[this]{ close(); });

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

        return a;
    };
    addCommand("Проверить","F7",Terminal::Check);
    addCommand("Собрать","F9",Terminal::Build);
    auto run = addCommand("Запустить","F5",Terminal::Run);
    build->addAction(terminal->stopAction);

    auto toggle = terminal->toggleViewAction();
    toggle->setShortcut(QKeySequence("Ctrl+J"));
    view->addAction(toggle);


    edit->addSeparator();
    action(edit,"Подсказки кода",QKeySequence("Ctrl+Space"),[this]{
        editor->setFocus();
        welcome->hide();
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
    action(help,"Горячие клавиши",{},[this,menu]{
        QStringList rows;
        for (auto group : menu->findChildren<QMenu *>())
            for (auto a : group->actions())
                if (!a->shortcut().isEmpty())
                    rows << a->text()+"    "+a->shortcut().toString(QKeySequence::NativeText);
        QMessageBox::information(this,"Горячие клавиши",rows.join('\n'));
    });
    action(help,"О программе",{},[this]{
        QMessageBox::about(this,"О программе","CodePad 0.4.0\nРедактор исходного кода на C++ и Qt 6.");
    });
    sidebarToggle = action(view,"Боковая панель",QKeySequence("Ctrl+B"),[this]{ updateLayout(); });
    sidebarToggle->setCheckable(true);
    sidebarToggle->setChecked(QSettings().value("sidebar",true).toBool());
    connect(collapse,&QToolButton::clicked,sidebarToggle,&QAction::trigger);

    sideButton(create,"new","Новый файл");
    sideButton(open,"open","Открыть файл");
    auto catalog = sideButton(templates->menuAction(),"code","Шаблоны");
    catalog->setMenu(templates);
    catalog->setPopupMode(QToolButton::InstantPopup);
    sideButton(terminal->commands.at(1),"build","Собрать");
    nav->addSpacing(13);
    nav->addWidget(new QLabel("Недавние файлы"));
    auto scroll = new QScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet("QScrollArea, QWidget#history { background:#171717; }");
    auto history = new QWidget;
    history->setObjectName("history");
    recent = new QVBoxLayout(history);
    recent->setContentsMargins(0,0,0,0);
    recent->setSpacing(1);
    scroll->setWidget(history);
    nav->addWidget(scroll,1);
    updateRecent(false);
    sideButton(help->actions().first(),"keys","Горячие клавиши");

    auto tool = [top](QAction *a,QString icon,bool label=false) {
        auto b = new QToolButton;
        a->setIcon(symbol(icon));
        a->setToolTip(a->text()+"  "+a->shortcut().toString());
        b->setDefaultAction(a);
        b->setIconSize({19,19});
        if (label) b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        top->addWidget(b);
        return b;
    };
    secondary << tool(undo,"undo") << tool(redo,"redo");
    tool(saveAction,"save");
    tool(toggle,"terminal");
    secondary << tool(terminal->commands.first(),"check",true);
    auto play = tool(run,"play",true);
    play->setObjectName("run");
    auto stop = new QToolButton;
    stop->setDefaultAction(terminal->stopAction);
    stop->setObjectName("stop");
    top->addWidget(stop);
    stop->hide();
    connect(run,&QAction::changed,this,[play,stop,run]{
        play->setVisible(run->isEnabled());
        stop->setVisible(!run->isEnabled());
    });
    for (auto list : menu->findChildren<QMenu *>()) addActions(list->actions());

    welcome = new QWidget(editor);
    welcome->setObjectName("welcome");
    welcome->setAttribute(Qt::WA_StyledBackground);
    auto intro = new QVBoxLayout(welcome);
    intro->setSpacing(16);
    intro->addStretch(5);
    auto icon = new QLabel;
    icon->setPixmap(symbol("logo").pixmap(48,48));
    intro->addWidget(icon,0,Qt::AlignCenter);
    auto title = new QLabel("С чего начнём?");
    title->setObjectName("hero");
    intro->addWidget(title,0,Qt::AlignCenter);
    auto text = new QLabel("Начни печатать или выбери шаблон программы");
    text->setObjectName("subtitle");
    intro->addWidget(text,0,Qt::AlignCenter);
    intro->addSpacing(3);
    auto shortcuts = new QHBoxLayout;
    shortcuts->addStretch();
    auto quick = [&](QString label, QAction *a) {
        auto b = new QPushButton(label);
        b->setFocusPolicy(Qt::NoFocus);
        shortcuts->addWidget(b);
        connect(b,&QPushButton::clicked,a,&QAction::trigger);
        return b;
    };
    quick("Новый C++",findChild<QAction *>("cppMain"))->setObjectName("primary");
    quick("Новый C",findChild<QAction *>("cMain"));
    quick("Открыть…",open);
    shortcuts->addStretch();
    intro->addLayout(shortcuts);
    intro->addStretch(7);
    connect(editor,&QPlainTextEdit::textChanged,welcome,&QWidget::hide);
    connect(language,&QComboBox::activated,welcome,&QWidget::hide);
    editor->installEventFilter(this);
    connect(terminal,&QDockWidget::visibilityChanged,welcome,[this](bool visible){
        if (visible) welcome->hide();
    });
}

bool MainWindow::eventFilter(QObject *watched,QEvent *event)
{
    if (watched==editor && event->type()==QEvent::Resize) {
        welcome->setGeometry(editor->rect());
        if (editor->height()<275) welcome->hide();
    }
    return QMainWindow::eventFilter(watched,event);
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    if (sidebarToggle) updateLayout();
}

void MainWindow::updateLayout()
{
    const bool expanded = width() >= 810 && sidebarToggle->isChecked();
    sidebar->setVisible(expanded);
    menuWidget()->findChild<QWidget *>("brandArea")->setFixedWidth(expanded ? 238 : 212);
    for (auto b : secondary) b->setVisible(width()>=830);
    sidebarToggle->setEnabled(width()>=810);
    menuWidget()->findChild<QToolButton *>("collapse")->setVisible(width()>=810);
}

void MainWindow::updateRecent(bool remember)
{
    QSettings settings;
    auto paths = settings.value("recent").toStringList();
    if (remember) {
        paths.removeAll(currentPath);
        paths.prepend(currentPath);
        paths = paths.mid(0,10);
        settings.setValue("recent",paths);
    }
    while (auto item = recent->takeAt(0)) {
        if (auto w = item->widget()) { w->hide(); w->deleteLater(); }
        delete item;
    }
    for (const auto &path : paths) {
        auto b = new QToolButton;
        b->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        b->setIcon(symbol("file"));
        b->setToolTip(path);
        if (path == currentPath) b->setStyleSheet("background:#303030;");
        b->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Fixed);
        b->setText("  "+b->fontMetrics().elidedText(QFileInfo(path).fileName(),Qt::ElideMiddle,150).replace("&","&&"));
        connect(b,&QToolButton::clicked,this,[this,path]{
            if (path!=currentPath) openFile(path);
            editor->setFocus();
        });
        recent->addWidget(b);
    }
    if (paths.isEmpty()) recent->addWidget(new QLabel("Пока нет файлов"));
    else {
        auto clear = new QToolButton;
        clear->setText("Очистить список");
        clear->setStyleSheet("color:#aaa; font-size:12px;");
        connect(clear,&QToolButton::clicked,this,[this]{
            QSettings().remove("recent");
            updateRecent(false);
        });
        recent->addWidget(clear);
    }
    recent->addStretch();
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
    welcome->hide();
    updateRecent(true);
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
    welcome->hide();
    updateRecent(true);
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
    QSettings().setValue("sidebar",sidebarToggle->isChecked());
    terminal->stop();
    QSettings().setValue("geometry",saveGeometry());
    event->accept();
}
