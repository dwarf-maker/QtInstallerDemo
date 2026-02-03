#include "mainwindow.h"
#include "installworker.h"
#include "comboboxdelegate.h"
#include <QProcess>
#include <QFile>
#include <QDir>
#include <QMessageBox>
#include <QTextStream>
#include <QApplication>
#include <QDebug>
#include <QThread>
#include <QAbstractItemView>


MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    resize(400, 200);
    buildUI();
    setState(State::Start);
}

QStringList getDebFiles(const QString &resourcePath)
{
    QStringList files;
    QDir dir(resourcePath);
    for (const QFileInfo &fi : dir.entryInfoList(QStringList() << "*.deb", QDir::Files)) {
        files << fi.absoluteFilePath();
    }
    return files;
}

QStringList sortDebs(const QStringList &debFiles)
{
    QStringList sorted;
    sorted << debFiles.filter("lib");
    sorted << debFiles.filter("client-common");
    sorted << debFiles.filter("common");
    sorted << debFiles.filter("client");
    for (const QString &f : debFiles) {
        if (!f.contains("lib") && !f.contains("common") && !f.contains("client"))
            sorted << f;
    }
    return sorted;
}

void MainWindow::populateComboFromResources()
{
    QFile file(":/packages/packages_list.txt");
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
    {
        QTextStream in(&file);
        QStringList packages;
        while (!in.atEnd()) {
            QString line = in.readLine().trimmed();
            if (!line.isEmpty()) packages << line;
        }
        combo->addItems(packages);
    }
}

void MainWindow::buildUI()
{
    setWindowTitle("Установщик пакетов");
    resize(420, 260);
    setStyleSheet("background-color: #f5f5f5;");

    createWidgets();
    setupLayouts();
    setupStyles();
    setupConnections();
}

void MainWindow::createWidgets()
{
    frame = new QFrame(this);
    frame->setFrameShape(QFrame::NoFrame);

    headerLabel = new QLabel("Шаг 1: Информация", frame);
    descriptionLabel = new QLabel("Нажмите далее для продолжения", frame);
    stepLabel = new QLabel("Невойся Максим Александрович", frame);

    combo = new QComboBox(frame);
    combo->setItemDelegate(new ComboBoxDelegate(combo));
    combo->view()->window()->setWindowFlags(Qt::Popup | Qt::FramelessWindowHint);
    combo->view()->window()->setAttribute(Qt::WA_TranslucentBackground);
    populateComboFromResources();
    combo->hide();

    progressBar = new QProgressBar(frame);
    progressBar->setRange(0, 100);
    progressBar->setValue(0);
    progressBar->hide();
    progressBar->setFixedHeight(23);
    progressBar->setMaximumWidth(250);

    nextBtn = new QPushButton("Далее", this);
    backBtn = new QPushButton("Назад", this);
    backBtn->hide();

    buttonsPanel = new QWidget(this);
}

void MainWindow::setupLayouts()
{
    frameLayout = new QVBoxLayout(frame);
    frameLayout->setContentsMargins(15,15,15,15);
    frameLayout->setSpacing(10);

    frameLayout->addItem(new QSpacerItem(0,0,QSizePolicy::Minimum,QSizePolicy::Expanding));
    frameLayout->addWidget(headerLabel, 0, Qt::AlignHCenter);

    descLayout = new QHBoxLayout;
    descLayout->addWidget(descriptionLabel);
    frameLayout->addLayout(descLayout);

    frameLayout->addWidget(stepLabel, 0, Qt::AlignHCenter);
    frameLayout->addWidget(combo, 0, Qt::AlignHCenter);

    progressLayout = new QHBoxLayout;
    progressLayout->addWidget(progressBar);
    frameLayout->addLayout(progressLayout);
    frameLayout->addItem(new QSpacerItem(0,0,QSizePolicy::Minimum,QSizePolicy::Expanding));

    btnLayout = new QHBoxLayout(buttonsPanel);
    btnLayout->setContentsMargins(0,0,0,0);
    btnLayout->addWidget(backBtn);
    btnLayout->addStretch();
    btnLayout->addWidget(nextBtn);
    buttonsPanel->setFixedHeight(35);

    mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(frame);
    mainLayout->addWidget(buttonsPanel);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(20,20,20,20);
    setLayout(mainLayout);
}

void MainWindow::setupStyles()
{
    frame->setObjectName("mainFrame");
    headerLabel->setObjectName("headerLabel");
    descriptionLabel->setObjectName("descriptionLabel");
    stepLabel->setObjectName("stepLabel");
    combo->setObjectName("comboBox");
    progressBar->setObjectName("progressBar");
    nextBtn->setObjectName("nextBtn");
    backBtn->setObjectName("backBtn");

    QFile styleFile(":/styles/styles.qss");
    if(styleFile.open(QIODevice::ReadOnly)) {
        QString style = styleFile.readAll();
        qApp->setStyleSheet(style);
        styleFile.close();
    }

    frame->setStyleSheet("background-color:#ffffff; border-radius:8px;");

    combo->setStyleSheet(R"(
        QComboBox { background-color: #ffffff; color: #333333; border:none; border-radius:6px; padding:6px 30px 6px 10px; font-size:14px; min-height:28px; }
        QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: top right; width:30px; border-left:none; }
        QComboBox::down-arrow { width:12px; height:12px; image:url(:/icons/arrow_down.png); }
        QComboBox:hover{ background-color:#f0f8ff; }
        QComboBox QAbstractItemView { background-color:#fff; border-radius:6px; border:none; selection-background-color:#0078d7; selection-color:#fff; outline:0; padding:2px; font-size:14px; }
        QComboBox QAbstractItemView::item:hover { background-color:#cce7ff; }
        QComboBox QAbstractItemView::item { padding:8px; min-height:28px; }
    )");

    nextBtn->setStyleSheet("QPushButton { background-color:#0078d7; color:white; border-radius:6px; padding:8px 16px; font-size:14px; } QPushButton:hover{background-color:#005a9e;} QPushButton:pressed{background-color:#004578;}");
    backBtn->setStyleSheet("QPushButton { background-color:#e0e0e0; color:#333; border-radius:6px; padding:8px 16px; font-size:14px; } QPushButton:hover{background-color:#cccccc;} QPushButton:pressed{background-color:#aaaaaa;}");
}

void MainWindow::setupConnections()
{
    connect(nextBtn, &QPushButton::clicked, this, &MainWindow::onNext);
    connect(backBtn, &QPushButton::clicked, this, &MainWindow::onBack);
}

void MainWindow::startWorker(const QStringList& files, const QString& script)
{
    m_installThread = new QThread(this);
    m_currentWorker = new InstallWorker(files, script);

    m_currentWorker->moveToThread(m_installThread);

    connect(m_installThread, &QThread::started,
            m_currentWorker, &InstallWorker::startInstallation);

    connect(m_currentWorker, &InstallWorker::progressChanged,
            progressBar, &QProgressBar::setValue);

    connect(m_currentWorker, &InstallWorker::installCompleted, this, [this]{
        setState(State::Done);
    });

    connect(m_currentWorker, &InstallWorker::canceled, this, [this]{
        setState(State::Select);
    });

    connect(m_currentWorker, &InstallWorker::finished,
            this, &MainWindow::cleanupWorker);

    m_installThread->start();
}

void MainWindow::cleanupWorker()
{
    if (m_installThread)
        m_installThread->quit();

    if (m_currentWorker)
        m_currentWorker->deleteLater();

    if (m_installThread)
        m_installThread->deleteLater();

    m_currentWorker.clear();
    m_installThread.clear();
}



void MainWindow::setState(State s)
{
    m_state = s;

    switch (s)
    {
    case State::Start:
        headerLabel->setText("Шаг 1: Информация");
        descriptionLabel->setText("Нажмите далее для продолжения");

        stepLabel->show();
        combo->hide();
        progressBar->hide();

        backBtn->hide();
        nextBtn->setText("Далее");
        nextBtn->setEnabled(true);
        break;

    case State::Select:
        headerLabel->setText("Шаг 2: Выбор пакета");
        descriptionLabel->setText("Выберите пакет для установки");

        stepLabel->hide();
        combo->show();
        progressBar->hide();

        backBtn->show();
        backBtn->setText("Назад");
        nextBtn->setEnabled(true);

        nextBtn->show();
        nextBtn->setText("Установить");
        nextBtn->setEnabled(true);
        break;

    case State::Install:
        headerLabel->setText("Установка");
        descriptionLabel->setText("Выполняется установка...");

        stepLabel->hide();
        combo->hide();
        progressBar->show();

        backBtn->show();
        backBtn->setText("Отмена");

        nextBtn->setText("Установка...");
        nextBtn->setEnabled(false);
        break;

    case State::Cancelling:
        headerLabel->setText("Отмена");
        descriptionLabel->setText("Выполняется отмена установки...");

        stepLabel->hide();
        combo->hide();
        progressBar->show();

        backBtn->hide();
        nextBtn->setEnabled(false);

        nextBtn->hide();
        nextBtn->setEnabled(false);
        break;

    case State::Done:
        headerLabel->setText("Готово");
        descriptionLabel->setText("Установка завершена");

        stepLabel->hide();
        combo->hide();
        progressBar->show();
        progressBar->setValue(100);

        backBtn->hide();
        nextBtn->setText("Готово");
        nextBtn->setEnabled(true);
        break;
    }
}

void MainWindow::onNext()
{
    switch (m_state)
    {
    case State::Start:
        setState(State::Select);
        break;

    case State::Select:
        if (!m_currentWorker || m_currentWorker->isCanceled())
        {
            setState(State::Install);
            installPackage(combo->currentText());
        }
        break;

    case State::Install:
        break;

    case State::Cancelling:
        break;

    case State::Done:
        close();
        break;
    }
}

void MainWindow::onBack()
{
    switch (m_state)
    {
    case State::Select:
        setState(State::Start);
        break;

    case State::Install:
        if (m_currentWorker)
            QMetaObject::invokeMethod(m_currentWorker, "cancelInstallation", Qt::QueuedConnection);

        setState(State::Cancelling);
        break;

    default:
        break;
    }
}

QString MainWindow::createInstallScript()
{
    QFile scriptTemplate(":/scripts/install_template.sh");
    if (!scriptTemplate.open(QIODevice::ReadOnly))
    {
        QMessageBox::critical(this, "Ошибка", "Не удалось открыть шаблон скрипта из ресурсов");
        return "";
    }

    QByteArray scriptData = scriptTemplate.readAll();
    scriptTemplate.close();

    QString scriptPath = QDir::temp().filePath("install.sh");
    QFile scriptFile(scriptPath);
    if (!scriptFile.open(QIODevice::WriteOnly))
    {
        QMessageBox::critical(this, "Ошибка", "Не удалось создать временный скрипт install.sh");
        return "";
    }

    scriptFile.write(scriptData);
    scriptFile.close();

    QFile::setPermissions(scriptPath,
                          QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner |
                              QFileDevice::ReadGroup | QFileDevice::ExeGroup |
                              QFileDevice::ReadOther | QFileDevice::ExeOther);

    return scriptPath;
}

void MainWindow::installPackage(const QString& name)
{
    QStringList sortedDebs = sortDebs(getDebFiles(":/packages/" + name));

    if (sortedDebs.isEmpty()) {
        QMessageBox::critical(this, "Ошибка", "Пакеты не найдены");
        return;
    }

    QStringList tmpFiles;

    for (const QString &debResourcePath : sortedDebs)
    {
        QString tmpPath = QDir::temp().filePath(QFileInfo(debResourcePath).fileName());
        QFile resFile(debResourcePath);

        if (!resFile.open(QIODevice::ReadOnly)) {
            QMessageBox::critical(this, "Ошибка", "Не удалось открыть:\n" + debResourcePath);
            return;
        }

        QFile outFile(tmpPath);
        if (!outFile.open(QIODevice::WriteOnly)) {
            QMessageBox::critical(this, "Ошибка", "Не удалось создать:\n" + tmpPath);
            return;
        }

        outFile.write(resFile.readAll());
        outFile.close();
        resFile.close();

        tmpFiles << tmpPath;
    }

    QString scriptPath = createInstallScript();
    if (scriptPath.isEmpty())
        return;

    progressBar->setRange(0, 100);
    progressBar->setValue(0);
    progressBar->show();

    startWorker(tmpFiles, scriptPath);
}
