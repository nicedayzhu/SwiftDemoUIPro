// Linux offscreen test only. Build with -fno-access-control and isolated XDG_CONFIG_HOME.
#include "LauncherWindow.h"
#include <QApplication>
#include <QTimer>
#include <QTest>
#include "Appearance.h"
#include <QPushButton>
#include <QCheckBox>
#include <QTemporaryDir>
#include <QSettings>
#include <cassert>
#ifdef Q_OS_WIN
#error This simulation uses the non-Windows process stub.
#endif
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    app.setStyle("Fusion");
    app.setProperty("disableAutoUpdateCheck",true);
    app.setProperty("uiLanguageOverride","en");
    QTemporaryDir folder;
    assert(folder.isValid());
    QSettings settings("SwiftTools","SwiftDemoLauncher");
    settings.clear();
    for (auto file:{"cs2.exe","gameinfo.gi","nuke.dem"}) {
        QFile f(folder.filePath(file));
        assert(f.open(QIODevice::WriteOnly));
    }
    LauncherWindow w;
    w.paths_.cs2Exe=folder.filePath("cs2.exe");
    w.paths_.csgoDir=folder.path();
    w.paths_.gameInfo=folder.filePath("gameinfo.gi");
    w.setDemoPath(folder.filePath("nuke.dem"));
    w.show();
    app.processEvents();
    auto *night=w.findChild<QCheckBox*>("Night");
    assert(night && night->isChecked());
    night->click();
    assert(!settings.value("nightMode").toBool());
    QTest::qWait(300);
    assert(night->text()=="Day mode");
    night->click();
    assert(settings.value("nightMode").toBool());
    QTest::qWait(300);
    assert(night->text()=="Night mode");
    auto *slider=w.findChild<QSlider*>();
    slider->setValue(42);
    QTest::qWait(300);
    assert(settings.value("wallpaperShade").toInt()==42);
    assert(qRound(static_cast<Backdrop*>(w.centralWidget())->shade)==42);
    w.demoPreparationInProgress_=true;
    w.refreshState();
    assert(w.stopButton_->isEnabled() && w.stopButton_->text()=="Cancel launch");
    w.quickStop_->click();
    assert(w.cancel_ && !w.stopButton_->isEnabled());
    w.cancel_=false;
    w.demoPreparationInProgress_=false;
    w.playback_.begin(w.paths_.cs2Exe);
    w.refreshState();
    assert(w.quickStop_->isVisible() && w.quickStop_->text()=="Stop CS2");
    assert(!w.startButton_->isEnabled());
    w.stopButton_->click();
    assert(w.playback_.stopping() && !w.quickStop_->isEnabled());
    assert(!w.playback_.forceStop());
    w.playback_.clear();
    w.refreshState();
    assert(w.startButton_->isEnabled() && !w.quickStop_->isVisible());
    qInfo("Stop controls, launch cancellation state and night toggle passed");
}
