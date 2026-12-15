#include "MainWindow.h"
#include <QPushButton>
#include <QToolButton>
#include "compiler/Terminal.h"
#include <QTextBlock>
#include <QLineEdit>
#include <QStandardPaths>
#include <QAction>
#include <QComboBox>
#include <QListWidget>
#include <QWindow>
#include <QSettings>
#include <QMessageBox>
#include <QAbstractButton>
#include <QPlainTextEdit>
#include <QFileDialog>
#include <QTest>
#include <QTimer>
#include <QTemporaryDir>

class EditorTests : public QObject {
    Q_OBJECT
    QTemporaryDir dir;
    static void answer(QMessageBox::StandardButton choice) {
        QTimer::singleShot(0, [choice] {
            auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            QVERIFY(box);
            box->button(choice)->click();
        });
    }
private slots:
    void interfaceLayout() {
        QSettings().remove("sidebar");
        MainWindow w;
        w.resize(1100,720);
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        auto sidebar = w.findChild<QDockWidget *>("sidebar");
        auto welcome = w.findChild<QWidget *>("welcome");
        auto e = static_cast<QPlainTextEdit *>(w.centralWidget());
        QVERIFY(sidebar->isVisible());
        QVERIFY(welcome->isVisible());
        QTest::mouseClick(w.findChild<QPushButton *>("primary"), Qt::LeftButton);
        QVERIFY(!welcome->isVisible());
        QVERIFY(e->toPlainText().contains("#include <iostream>"));
        QTest::keyClick(e,Qt::Key_B,Qt::ControlModifier);
        QVERIFY(!sidebar->isVisible());
        QTest::keyClick(e,Qt::Key_B,Qt::ControlModifier);
        QVERIFY(sidebar->isVisible());
        auto path = dir.filePath("first.cpp");
        QVERIFY(w.saveTo(path));
        QTest::keyClick(e,Qt::Key_N,Qt::ControlModifier);
        QVERIFY(e->toPlainText().isEmpty());
        QCoreApplication::processEvents();
        for (auto b : sidebar->findChildren<QToolButton *>()) {
            if (b->isVisible() && b->toolTip()==path) {
                QTest::mouseClick(b,Qt::LeftButton);
                break;
            }
        }
        QVERIFY(e->toPlainText().contains("#include <iostream>"));
        w.resize(550,390);
        QVERIFY(!sidebar->isVisible());
        QVERIFY(w.findChild<QToolButton *>("run")->isVisible());
        w.resize(1100,720);
        QVERIFY(sidebar->isVisible());
    }
    void colors() {
        MainWindow w;
        auto e = static_cast<QPlainTextEdit *>(w.centralWidget());
        e->setPlainText("int test() { return 12; } // int\n/* comment\nint */ \"int\"");
        QCoreApplication::processEvents();
        auto color = [e](int line, int index) -> QColor {
            auto block = e->document()->findBlockByNumber(line);
            for (const auto &span : block.layout()->formats())
                if (index >= span.start && index < span.start+span.length)
                    return span.format.foreground().color();
            return {};
        };
        QVERIFY(color(0,0).isValid());
        QVERIFY(color(0,0) != color(0,13));
        QVERIFY(color(0,4) != color(0,0));
        QVERIFY(color(0,20) != color(0,13));
        QCOMPARE(color(0,29),color(2,0));
        QVERIFY(color(2,8) != color(0,0));
        w.findChild<QComboBox *>()->setCurrentIndex(0);
        QVERIFY(!color(0,0).isValid());
    }
    void compilerAndTerminal() {
        if (QStandardPaths::findExecutable("gcc").isEmpty() ||
            QStandardPaths::findExecutable("g++").isEmpty())
            QSKIP("GCC and G++ required");
        MainWindow w;
        w.show();
        auto terminal = static_cast<Terminal *>(w.findChild<QDockWidget *>());
        auto out = w.findChild<QPlainTextEdit *>("output");
        auto input = w.findChild<QLineEdit *>();
        auto e = static_cast<QPlainTextEdit *>(w.centralWidget());
        e->setPlainText("int main() { return 0; }");
        QVERIFY(QTest::qWaitForWindowActive(&w));
        QTest::keyClick(e,Qt::Key_F7);
        QTRY_VERIFY(out->toPlainText().contains("без ошибок"));
        e->setPlainText("int main() { broken; }");
        terminal->commands.at(2)->trigger();
        QTRY_VERIFY(out->toPlainText().contains("с ошибкой"));
        QVERIFY(out->toPlainText().contains("broken"));
        QVERIFY(!out->toPlainText().contains("Запуск программы"));
        e->setPlainText("#include <iostream>\nint main(){ int n; std::cin>>n; std::cout<<n+1; }");
        terminal->commands.at(2)->trigger();
        QTRY_VERIFY(input->isEnabled());
        input->setText("41");
        QTest::keyClick(input,Qt::Key_Return);
        QTRY_VERIFY(out->toPlainText().contains("код 0"));
        QVERIFY(out->toPlainText().contains("42"));
        w.findChild<QComboBox *>()->setCurrentIndex(1);
        e->setPlainText("#include <stdio.h>\nint main(void){return getchar();}");
        terminal->commands.at(1)->trigger();
        QTRY_VERIFY(out->toPlainText().contains("Сборка завершена"));
        QVERIFY(!input->isEnabled());
        terminal->commands.at(2)->trigger();
        QTRY_VERIFY(input->isEnabled());
        terminal->stopAction->trigger();
        QTRY_VERIFY(out->toPlainText().contains("Остановлено"));
    }
    void templatesAndCompletion() {
        MainWindow w;
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        auto e = w.findChild<QPlainTextEdit *>();
        auto menu = e->findChild<QListWidget *>();
        auto lang = w.findChild<QComboBox *>();
        w.findChild<QAction *>("cMain")->trigger();
        QCOMPARE(lang->currentText(),QString("C"));
        QVERIFY(e->document()->isModified());
        QVERIFY(e->toPlainText().contains("int main(void)"));
        QTest::keyClicks(e,"pri");
        QVERIFY(menu->isVisible());
        QTest::keyClick(e,Qt::Key_Tab);
        QTest::keyClicks(e,"Ok");
        QVERIFY(e->toPlainText().contains("    printf(\"Ok\\n\");"));
        auto original = e->toPlainText();
        answer(QMessageBox::Cancel);
        w.findChild<QAction *>("cppMain")->trigger();
        QCOMPARE(e->toPlainText(),original);
        QVERIFY(w.saveTo(dir.filePath("main.c")));
        w.findChild<QAction *>("cppMain")->trigger();
        QCOMPARE(lang->currentText(),QString("C++"));
        QTest::keyClicks(e,"std::co");
        QVERIFY(menu->isVisible());
        QTest::keyClick(e,Qt::Key_Return);
        QVERIFY(e->toPlainText().contains("    std::cout << \"\" << '\\n';"));
        e->undo();
        QVERIFY(e->toPlainText().contains("    std::co\n"));
        QVERIFY(w.saveTo(dir.filePath("main.cpp")));
        QVERIFY(w.openFile(dir.filePath("main.c")));
        QCOMPARE(lang->currentText(),QString("C"));
    }
    void completionKeys() {
        MainWindow w;
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        auto e = w.findChild<QPlainTextEdit *>();
        auto menu = e->findChild<QListWidget *>();
        QTest::keyClick(e,Qt::Key_Space,Qt::ControlModifier);
        QVERIFY(menu->isVisible());
        QTest::keyClick(e,Qt::Key_Down);
        QCOMPARE(menu->currentRow(),1);
        QTest::keyClick(e,Qt::Key_Escape);
        QVERIFY(!menu->isVisible());
        QTest::keyClicks(e,"    fo");
        QTest::keyClick(e,Qt::Key_Tab);
        QCOMPARE(e->toPlainText(),QString("    for (int i = 0; i < 10; ++i) {\n        \n    }"));
        QCOMPARE(e->textCursor().positionInBlock(),8);
        QTest::keyClicks(e,"// cou");
        QVERIFY(!menu->isVisible());
    }
    void initTestCase() {
        QVERIFY(dir.isValid());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,dir.path());
        QCoreApplication::setOrganizationName("CodePadTests");
    }
    void roundTrip() {
        const auto path = dir.filePath("пример.cpp");
        const QByteArray data = QByteArray("\xef\xbb\xbf")+"// Привет 🌍\r\nint main() {}\r\n";
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        QCOMPARE(file.write(data),data.size());
        file.close();
        MainWindow w;
        QVERIFY(!w.findChild<QPlainTextEdit *>()->document()->isModified());
        QVERIFY(w.openFile(path));
        QVERIFY(w.saveTo(path));
        QVERIFY(file.open(QIODevice::ReadOnly));
        QCOMPARE(file.readAll(),data);
    }
    void editing() {
        MainWindow w;
        QVERIFY(!w.findChild<QPlainTextEdit *>()->document()->isModified());
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        auto e = w.findChild<QPlainTextEdit *>();
        QTest::keyClick(e,Qt::Key_Tab);
        e->insertPlainText("{");
        QTest::keyClick(e,Qt::Key_Return);
        QCOMPARE(e->toPlainText(),QString("    {\n        "));
        QVERIFY(w.windowTitle().startsWith("*"));
        QTest::keyClick(e,Qt::Key_Z,Qt::ControlModifier);
        QCOMPARE(e->toPlainText(),QString("    {"));
        QTest::keyClick(e,Qt::Key_Y,Qt::ControlModifier);
        QCOMPARE(e->blockCount(),2);
        answer(QMessageBox::Cancel);
        QVERIFY(!w.close());
        w.windowHandle()->requestActivate();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        answer(QMessageBox::Discard);
        QTest::keyClick(e,Qt::Key_N,Qt::ControlModifier);
        QVERIFY(e->toPlainText().isEmpty());
        QVERIFY(!e->document()->isModified());
    }
    void saveOnClose() {
        MainWindow w;
        QVERIFY(!w.findChild<QPlainTextEdit *>()->document()->isModified());
        auto e = w.findChild<QPlainTextEdit *>();
        auto path = dir.filePath("new.txt");
        QVERIFY(w.saveTo(path));
        e->insertPlainText("тест");
        answer(QMessageBox::Save);
        QVERIFY(w.close());
        QFile f(path);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(),QByteArray("тест"));
    }
    void failedOperationsKeepBuffer() {
        MainWindow w;
        QVERIFY(!w.findChild<QPlainTextEdit *>()->document()->isModified());
        auto e = w.findChild<QPlainTextEdit *>();
        e->insertPlainText("draft");
        answer(QMessageBox::Ok);
        QVERIFY(!w.saveTo(dir.filePath("missing/file")));
        QVERIFY(e->document()->isModified());
        answer(QMessageBox::Cancel);
        QVERIFY(!w.openFile("anything"));
        QFile f(dir.filePath("invalid"));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("\xc3");
        f.close();
        answer(QMessageBox::Discard);
        QTimer::singleShot(5,[]{ answer(QMessageBox::Ok); });
        QVERIFY(!w.openFile(f.fileName()));
        QCOMPARE(e->toPlainText(),QString("draft"));
        QVERIFY(e->document()->isModified());
    }
    void largeFile() {
        MainWindow w;
        QVERIFY(!w.findChild<QPlainTextEdit *>()->document()->isModified());
        auto path = dir.filePath("large.cpp");
        QVERIFY(FileManager::write(path,QString("int i;\n").repeated(99999)+"// end",{}).isEmpty());
        QVERIFY(w.openFile(path));
        QCOMPARE(w.findChild<QPlainTextEdit *>()->blockCount(),100000);
    }
};
QTEST_MAIN(EditorTests)
#include "EditorTests.moc"
