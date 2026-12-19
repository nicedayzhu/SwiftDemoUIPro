#pragma once

#include "Cs2Manager.h"
#include "UpdateService.h"

#include <QMainWindow>
#include "PlaybackProcess.h"
#include <atomic>

class DemoLibrary;
class QCloseEvent;
class QCheckBox;
class QComboBox;
class QDragEnterEvent;
class QDragLeaveEvent;
class QDropEvent;
class QFrame;
class QLabel;
class QProgressBar;
class QPushButton;
class QResizeEvent;
class QStackedWidget;
class QTimer;
class QTranslator;

class LauncherWindow final : public QMainWindow
{
    Q_OBJECT

public:
    explicit LauncherWindow(QWidget *parent = nullptr);

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragLeaveEvent(QDragLeaveEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void closeEvent(QCloseEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void chooseDemo();
    void chooseCs2Directory();
    void installOrRepairMenu();
    void startWatchingDemo();
    void stopWatchingDemo();
    void refreshState();
    void checkForUpdates();
    void downloadMenuUpdate();
    void handleUpdateCheck(const UpdateInfo &info);
    void handleMenuDownload(bool ok, const QString &message);

private:
    void buildInterface();
    void applyStyle();
    void detectEnvironment();
    void setDemoPath(const QString &path, const QString &preferredArchiveEntry = {});
    void refreshDemoDetails();
    void showResult(const LauncherResult &result, bool dialogOnFailure = true);
    void setSecurityState(const QString &state, const QString &title, const QString &detail);
    bool loadLanguage(const QString &language);
    void changeLanguage(const QString &language);
    void selectPage(int index);
    void repolish(QWidget *widget);
    void refreshUpdateUi();
    void positionUpdateBubble();
    void refreshAdvancedOptionsUi();
    void openAdvancedLaunchOptionsDialog();

    Cs2Paths paths_;
    DemoLibrary *library_ = nullptr;
    PlaybackProcess playback_;
    std::atomic_bool cancel_{false};
    bool night_=true;
    QString wallpaper_;
    int shade_=65;
    QString demoPath_;
    QString demoArchiveEntry_;
    qint64 demoSize_ = 0;
    QString lastStatus_;
    QString currentLanguage_;
    QString advancedLaunchOptionsText_;
    bool trueViewEnabled_ = false;
    bool demoPreparationInProgress_ = false;
    bool updateCheckInProgress_ = false;
    bool updateBubbleDismissed_ = false;
    UpdateInfo updateInfo_;

    QLabel *securityBadge_ = nullptr;
    QFrame *warningCard_ = nullptr;
    QLabel *warningIcon_ = nullptr;
    QLabel *warningTitle_ = nullptr;
    QLabel *warningDetail_ = nullptr;
    QFrame *dropCard_ = nullptr;
    QFrame *updateBubble_ = nullptr;
    QLabel *demoName_ = nullptr;
    QLabel *demoMeta_ = nullptr;
    QLabel *cs2Path_ = nullptr;
    QLabel *vpkStatus_ = nullptr;
    QLabel *statusLabel_ = nullptr;
    QLabel *advancedOptionsSummary_ = nullptr;
    QFrame *advancedOptionsDisclosure_ = nullptr;
    QProgressBar *preparationProgress_ = nullptr;
    QLabel *updateStatus_ = nullptr;
    QLabel *updateBubbleText_ = nullptr;
    QPushButton *chooseDemoButton_ = nullptr;
    QPushButton *chooseCs2Button_ = nullptr;
    QPushButton *installButton_ = nullptr;
    QPushButton *startButton_ = nullptr;
    QPushButton *quickStop_=nullptr;
    QPushButton *stopButton_ = nullptr;
    QPushButton *checkUpdateButton_ = nullptr;
    QPushButton *launcherUpdateButton_ = nullptr;
    QPushButton *menuUpdateButton_ = nullptr;
    QCheckBox *trueViewCheckBox_ = nullptr;
    QPushButton *navReplayButton_ = nullptr;
    QPushButton *navMenuButton_ = nullptr;
    QPushButton *navAboutButton_ = nullptr;
    QComboBox *languageCombo_ = nullptr;
    QStackedWidget *pages_ = nullptr;
    QTimer *stateTimer_ = nullptr;
    QTranslator *translator_ = nullptr;
    UpdateService *updateService_ = nullptr;
};
