// Run in an isolated test settings directory.
#include "DemoLibrary.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QTimer>
#include <cassert>

int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir dir;
    assert(dir.isValid());
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,dir.path());
    QSettings s("SwiftTools","SwiftDemoLauncher");
    s.setValue("libraryFolder",dir.path());
    for(auto name:{"one.dem","two.dem.zst","three.zip","skip.txt"}) {
        QFile f(dir.filePath(name));
        assert(f.open(QIODevice::WriteOnly));
    }
    DemoLibrary lib(nullptr);
    QString choice;
    lib.choose=[&](QString p){choice=p;};
    lib.renamed=[&](QString,QString p){choice=p;};
    auto *table=lib.findChild<QTableWidget*>();
    assert(table->rowCount()==3);
    app.processEvents();
    table->setColumnWidth(1,680);
    DemoLibrary restored(nullptr);
    app.processEvents();
    assert(restored.findChild<QTableWidget*>()->columnWidth(1)==680);
    table->sortItems(1,Qt::AscendingOrder);
    assert(table->item(0,1)->text()=="one.dem");
    auto *search=lib.findChild<QLineEdit*>();
    search->setText("TWO");
    assert(table->isRowHidden(0) && !table->isRowHidden(2));
    search->clear();
    table->cellClicked(0,1);
    assert(choice==dir.filePath("one.dem"));
    lib.remember(choice);
    table->cellClicked(0,0);
    auto *mode=lib.findChild<QComboBox*>();
    mode->setCurrentIndex(1);
    assert(table->rowCount()==1);
    table->setCurrentCell(0,1);
    QTimer::singleShot(0,[]{
        auto *prompt=qobject_cast<QInputDialog*>(QApplication::activeModalWidget());
        assert(prompt);
        prompt->setTextValue("changed");
        prompt->accept();
    });
    for (auto *b:lib.findChildren<QPushButton*>()) if (b->text().startsWith("Rename")) b->click();
    assert(QFileInfo::exists(dir.filePath("changed.dem")));
    mode->setCurrentIndex(2);
    assert(table->rowCount()==1 && table->item(0,1)->text()=="changed.dem");
    qInfo("Manager tests passed");
}
