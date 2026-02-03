#ifndef INSTALLWORKER_H
#define INSTALLWORKER_H

#include <QObject>
#include <QStringList>
#include <QProcess>
#include <QMessageBox>

#include <QObject>
#include <QStringList>
#include <QProcess>

class InstallWorker : public QObject
{
    Q_OBJECT
public:
    InstallWorker(const QStringList &packages, const QString &scriptPath)
        : m_packages(packages), m_script(scriptPath) {}

    bool isCanceled();

signals:
    void progressChanged(int percent);
    void statusChanged(const QString &text);
    void errorOccurred(const QString &msg);
    void installCompleted(const QString &msg);
    void cancelling();
    void canceled();
    void finished();

public slots:
    void startInstallation();
    void cancelInstallation();

private:
    QStringList m_packages;
    QString m_script;

    QProcess *m_proc = nullptr;
    bool m_canceled = false;
};

#endif // INSTALLWORKER_H
