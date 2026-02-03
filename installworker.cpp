#include "installworker.h"
#include <QFile>

bool InstallWorker::isCanceled()
{
    return m_canceled;
}

void InstallWorker::startInstallation()
{
    QFile::remove("/tmp/cancel_install");
    m_canceled = false;

    if (m_packages.isEmpty()) {
        emit errorOccurred("Нет пакетов для установки!");
        emit finished();
        return;
    }

    m_proc = new QProcess(this);
    m_proc->setProcessChannelMode(QProcess::MergedChannels);

    QStringList args;
    args << m_script;
    args << m_packages;

    connect(m_proc, &QProcess::readyReadStandardOutput, this, [this]() {
        while (m_proc->canReadLine()) {
            QString line = m_proc->readLine().trimmed();

            if (line.startsWith("PROGRESS:")) {
                auto parts = line.split(":");
                int cur = parts[1].toInt();
                int total = parts[2].toInt();
                QString pkgName = parts[3];

                int percent = (total > 0) ? (cur * 100 / total) : 0;
                if (percent == 100) percent = 99;

                emit progressChanged(percent);
                emit statusChanged(pkgName);
            }
            else if (line == "CANCELED") {
                m_canceled = true;
            }
        }
    });

    connect(m_proc, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
            this, [this](int exitCode, QProcess::ExitStatus status) {
                m_proc->deleteLater();
                m_proc = nullptr;

                if (m_canceled)
                {
                    emit canceled();
                } else if (status == QProcess::CrashExit)
                {
                    emit errorOccurred("Процесс установки завершился аварийно!");
                } else if (exitCode != 0)
                {
                    emit errorOccurred(QString("Ошибка установки. Код: %1").arg(exitCode));
                } else
                {
                    emit progressChanged(100);
                    emit installCompleted("Установка завершена успешно!");
                }
                emit finished();
            });

    m_proc->start("pkexec", args);
}

void InstallWorker::cancelInstallation()
{
    emit cancelling();
    QFile flag("/tmp/cancel_install");
    flag.open(QIODevice::WriteOnly);
    flag.close();

    if (m_proc->state() != QProcess::NotRunning) {
        m_proc->terminate();
        m_proc->waitForFinished(1000);
        if (!(m_proc == nullptr) && m_proc->state() != QProcess::NotRunning)
            m_proc->kill();
    }
}
