#pragma once
#include "Appearance.h"
#include <QDateTime>
#include <QTimer>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QHeaderView>
#include <QInputDialog>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QTableWidget>
#include <QVBoxLayout>
#include <QComboBox>
#include <functional>
#include "LauncherWindow.h"

class DemoLibrary final : public QWidget {
    QSettings prefs{"SwiftTools","SwiftDemoLauncher"};
    QLineEdit *search = new QLineEdit(this);
    QComboBox *mode = new ChoiceBox(this);
    QTableWidget *list = new QTableWidget(0,4,this);
    QString folder, selected;
    QStringList stars, history;
    static QString label(const char *s) { return LauncherWindow::tr(s); }
    QString current() const {
        auto *cell = list->item(list->currentRow(),1);
        return cell ? cell->toolTip() : QString();
    }
    void filter() {
        for (int i=0;i<list->rowCount();++i)
            list->setRowHidden(i,!list->item(i,1)->text().contains(search->text(),Qt::CaseInsensitive));
    }
    void save() {
        prefs.setValue("favorites",stars);
        prefs.setValue("recent",history);
    }
    void reload() {
        list->setSortingEnabled(false);
        list->setRowCount(0);
        QStringList paths;
        if (mode->currentIndex()==2) paths=history;
        else if (mode->currentIndex()==1) paths=stars;
        else if (!folder.isEmpty()) {
            for (const auto &f: QDir(folder).entryInfoList({"*.dem","*.zip","*.dem.zst"},QDir::Files|QDir::Readable,QDir::NoSort))
                paths.append(f.absoluteFilePath());
        }
        for (const auto &p: paths) {
            QFileInfo f(p);
            if (!f.isFile()) continue;
            int i=list->rowCount();
            list->insertRow(i);
            auto *name=new QTableWidgetItem(f.fileName());
            name->setToolTip(p);
            list->setItem(i,0,new QTableWidgetItem(stars.contains(p)?"★":"☆"));
            list->setItem(i,1,name);
            list->setItem(i,2,new QTableWidgetItem(f.lastModified().toLocalTime().toString("yyyy-MM-dd HH:mm:ss")));
            auto *size=new QTableWidgetItem;
            size->setData(Qt::DisplayRole,qRound64(f.size()/104857.6)/10.0);
            list->setItem(i,3,size);
            if (p==selected) list->setCurrentCell(i,1);
        }
        list->setSortingEnabled(mode->currentIndex()!=2);
        list->horizontalHeader()->setSortIndicatorShown(mode->currentIndex()!=2);
        filter();
        search->setPlaceholderText(label("Search recordings (%1)").arg(list->rowCount()));
        search->setToolTip(folder);
    }
public:
    std::function<void(QString)> choose;
    std::function<void(QString,QString)> renamed;
    explicit DemoLibrary(QWidget *parent): QWidget(parent) {
        setObjectName("Recordings");
        folder=prefs.value("libraryFolder",prefs.value("lastDemoDirectory")).toString();
        stars=prefs.value("favorites").toStringList();
        history=prefs.value("recent").toStringList();
        auto *box=new QVBoxLayout(this);
        box->setContentsMargins(0,0,0,0);
        auto *row=new QHBoxLayout;
        box->addLayout(row);
        auto button=[&](QString text,auto fn){
            auto *b=new QPushButton(text,this);
            row->addWidget(b);
            connect(b,&QPushButton::clicked,this,fn);
        };
        button(label("Folder…"),[this]{
            QString dir=QFileDialog::getExistingDirectory(this,label("Folder…"),folder);
            if (dir.isEmpty()) return;
            folder=dir;
            prefs.setValue("libraryFolder",folder);
            search->clear();
            mode->setCurrentIndex(0);
            reload();
        });
        search->setClearButtonEnabled(true);
        row->addWidget(search,1);
        mode->addItems({label("All files"),label("Favorites"),label("History")});
        row->addWidget(mode);
        button(label("Refresh list"),[this]{reload();});
        button(label("Rename…"),[this]{
            QString src=current();
            if (src.isEmpty() || list->isRowHidden(list->currentRow())) return;
            QFileInfo f(src);
            QString ext=f.fileName().endsWith(".dem.zst",Qt::CaseInsensitive)?f.fileName().right(8):"."+f.suffix();
            QString base=QInputDialog::getText(this,label("Rename…"),label("New name without extension"),QLineEdit::Normal,f.fileName().chopped(ext.size())).trimmed();
            if (base.isEmpty()) return;
            QString dst=f.dir().filePath(base+ext);
            if (src==dst) return;
            if (base.contains('/') || base.contains('\\') || base.contains(':') || QFileInfo::exists(dst) || !QFile::rename(src,dst)) {
                QMessageBox::warning(this,label("Rename…"),label("Cannot rename. Check the name and file permissions."));
                return;
            }
            for (auto *values:{&stars,&history}) {
                int index=values->indexOf(src);
                if(index>=0) (*values)[index]=dst;
            }
            save();
            if (selected==src) selected=dst;
            renamed(src,dst);
            reload();
        });
        box->addWidget(list);
        list->setHorizontalHeaderLabels({"★",label("Recording"),label("Saved (modified)"),"MB"});
        auto *header=list->horizontalHeader();
        header->setSectionResizeMode(QHeaderView::Interactive);
        header->setMinimumSectionSize(34);
        header->setSectionResizeMode(0,QHeaderView::Fixed);
        list->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
        list->setTextElideMode(Qt::ElideMiddle);
        list->setWordWrap(false);
        list->setColumnWidth(1,320);
        list->setColumnWidth(0,40);
        list->setColumnWidth(2,185);
        list->setColumnWidth(3,78);
        bool restored=header->restoreState(prefs.value("recordingColumns3").toByteArray());
        if (!restored) QTimer::singleShot(0,this,[this]{
            list->setColumnWidth(1,qMax(260,list->viewport()->width()-303));
        });
        connect(header,&QHeaderView::sectionResized,this,[this,header](int,int,int){
            prefs.setValue("recordingColumns3",header->saveState());
        });
        header->setToolTip(label("Drag a divider to resize. Double-click to fit."));
        list->verticalHeader()->hide();
        list->verticalHeader()->setDefaultSectionSize(28);
        list->setFixedHeight(174);
        list->setSelectionBehavior(QAbstractItemView::SelectRows);
        list->setSelectionMode(QAbstractItemView::SingleSelection);
        list->setEditTriggers(QAbstractItemView::NoEditTriggers);
        list->setAlternatingRowColors(true);
        list->setShowGrid(false);
        list->sortItems(2,Qt::DescendingOrder);
        connect(search,&QLineEdit::textChanged,this,[this]{filter();});
        connect(mode,&QComboBox::currentIndexChanged,this,[this]{reload();});
        connect(list,&QTableWidget::cellClicked,this,[this](int i,int c){
            QString p=list->item(i,1)->toolTip();
            if (c==0) {
                if (!stars.removeAll(p)) stars.prepend(p);
                save();
                reload();
            } else choose(p);
        });
        reload();
    }
    void selectPath(const QString &p) {
        selected=p;
        if (mode->currentIndex()==0 && folder!=QFileInfo(p).absolutePath()) {
            folder=QFileInfo(p).absolutePath();
            prefs.setValue("libraryFolder",folder);
            reload();
        }
    }
    void remember(const QString &p) {
        history.removeAll(p);
        history.prepend(p);
        while(history.size()>100) history.removeLast();
        save();
        reload();
    }
};
