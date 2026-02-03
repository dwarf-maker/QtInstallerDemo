#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "installworker.h"
#include <QWidget>
#include <QFrame>
#include <QPushButton>
#include <QComboBox>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProcess>
#include <QProgressBar>
#include <QPointer>

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void onNext();
    void onBack();

private:
    enum class State
    {
        Start,
        Select,
        Install,
        Cancelling,
        Done
    };

    void buildUI();
    void createWidgets();
    void setupLayouts();
    void setupStyles();
    void setupConnections();

    void startWorker(const QStringList& files, const QString& script);
    void cleanupWorker();

    void setState(State s);
    void installPackage(const QString& name);
    void onInstallFinished(int exitCode, QProcess::ExitStatus status);
    void onInstallOutput();
    void onInstallError();
    void populateComboFromResources();

    QString createInstallScript();

    QPointer<InstallWorker> m_currentWorker;
    QPointer<QThread> m_installThread;

    QProcess *m_installerProc = nullptr;

    int m_totalPackages = 0;
    int m_installedPackages = 0;

    State m_state;

    // UI
    QFrame* frame;
    QLabel* headerLabel;
    QLabel* stepLabel;
    QLabel* descriptionLabel;
    QComboBox* combo;
    QPushButton* nextBtn;
    QPushButton* backBtn;
    QProgressBar* progressBar;
    QWidget* buttonsPanel;
    QVBoxLayout* frameLayout;
    QHBoxLayout* progressLayout;
    QHBoxLayout* btnLayout;
    QVBoxLayout* mainLayout;
    QHBoxLayout* descLayout;
};

#endif // MAINWINDOW_H
