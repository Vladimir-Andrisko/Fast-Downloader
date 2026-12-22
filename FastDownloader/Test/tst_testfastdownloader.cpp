#include <QTest>
#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <memory>
#include <iostream>
#include <string>

class TestFastDownloader : public QObject
{
    Q_OBJECT

    static constexpr bool EnableStep = false;

    std::unique_ptr<QTemporaryDir> Folder;
    QProcess Server, IPv4, IPv6;
    QByteArray Expected;

    const QRegularExpression MissingPattern{R"((?i)failed to retrieve file information|file (?:was )?not found|no such file|does not exist|error[^\r\n]*absent\.txt)"};
    const QRegularExpression LostPattern{R"((?i)disconnect|connection (?:was )?(?:lost|closed|reset)|remote host closed|download (?:failed|aborted|interrupted)|error:)"};
    const QRegularExpression SuccessPattern{R"((?i)download (?:completed|finished|successful))"};

    static QString Output(QProcess &Process) {
        return QString::fromLocal8Bit(Process.peek(128 * 1024));
    }

    static void Step(const char *Action) {
        if (!EnableStep)
            return;

        std::cout << "[Enter] " << Action << std::endl;
        std::string Line;
        std::getline(std::cin, Line);
    }

    // dumps the output buffer, then types given command on stdin.
    static bool SendCommand(QProcess &Client, const QByteArray &Command, bool Pause = true) {
        if (Client.state() != QProcess::Running)
            return false;

        const QByteArray PreviousOutput = Client.readAll();

        if (!PreviousOutput.isEmpty())
            qInfo().noquote() << PreviousOutput;

        qInfo().noquote() << QFileInfo(Client.program()).baseName() << ">" << Command;

        if (Pause)
            Step("Send command");

        return Client.write(Command + '\n') == Command.size() + 1;
    }

    bool StartProgram(QProcess &Process, const QString &Name, const QString &WorkDir) {
        QDir Root(QCoreApplication::applicationDirPath());
        const QString BuildConfig = Root.dirName();

        if (!Root.cdUp() || !Root.cdUp())
            return false;

        const QString Path = Root.filePath(Name + "/" + BuildConfig + "/" + Name + ".exe");
        Process.setWorkingDirectory(WorkDir);
        Process.setProcessChannelMode(QProcess::MergedChannels);
        Process.start(Path);

        if (Process.waitForStarted(3000))
            return true;

        qWarning().noquote() << Path << Process.errorString();
        return false;
    }

    static bool WriteTestFile(const QString &Path, const QByteArray &Data) {
        QFile File(Path);
        return File.open(QIODevice::WriteOnly) && File.write(Data) == Data.size() && File.flush();
    }

    static QString FindFile(const QProcess &Client, const QString &Name) {
        QDirIterator Files(Client.workingDirectory(), QStringList{Name}, QDir::Files, QDirIterator::Subdirectories);
        return Files.hasNext() ? Files.next() : QString();
    }

    static QByteArray ReadDownload(const QProcess &Client) {
        const QString Path = FindFile(Client, "sample.txt");
        if (Path.isEmpty())
            return {};

        QFile File(Path);
        return File.open(QIODevice::ReadOnly) ? File.readAll() : QByteArray();
    }

    bool TransferActive(QProcess &Client) {
        const QString PeerAddress = (&Client == &IPv4) ? "127.0.0.1" : "\"::1\"";

        return Output(Server).contains(PeerAddress) && !Output(Client).contains(SuccessPattern) && !FindFile(Client, "sample.txt").isEmpty() && ReadDownload(Client) != Expected;
    }

    bool VerifyFile(const QProcess &Client) const {
        const QByteArray Actual = ReadDownload(Client);
        if (Actual.size() != Expected.size()) {
            qWarning() << "Expected bytes:" << Expected.size() << ", but received:" << Actual.size() << " in " << Client.workingDirectory() << "\n";
            return false;
        }
        for (qsizetype Index = 0; Index < Expected.size(); ++Index) {
            if (Actual[Index] != Expected[Index]) {
                qWarning() << "First difference at offset" << Index << "expected:" << Expected[Index] << "received:" << Actual[Index] << "\n";
                return false;
            }
        }
        return true;
    }

    // Regex for <anything>.txt, used to compare filenames
    static QStringList FileNames(QProcess &Client) {
        static const QRegularExpression Pattern(R"([A-Za-z0-9_.-]+\.txt\b)");
        auto Matches = Pattern.globalMatch(Output(Client));
        QStringList Names;

        while (Matches.hasNext())
            Names.append(Matches.next().captured());

        Names.sort();

        return Names;
    }

    // Regex that checks if arg size is in output
    static bool HasSize(QProcess &Client, qint64 Size) {
        const QRegularExpression Number(QStringLiteral(R"(\b%1\b)").arg(Size));
        const QString Text = Output(Client);

        return Text.contains("sample.txt") && Text.contains(Number);
    }

    static void StopProcess(QProcess &Process, bool IsClient) {
        if (Process.state() != QProcess::NotRunning && IsClient) {
            Process.write("quit\n");
            Process.waitForFinished(2000);
        }

        if (Process.state() != QProcess::NotRunning) {
            Process.kill();
            Process.waitForFinished(3000);
        }

        if (Process.isOpen()) {
            const QByteArray Log = Process.readAll();

            if (!Log.isEmpty())
                qInfo().noquote() << QFileInfo(Process.program()).baseName() << Log;
        }
    }

    void StopAll() {
        StopProcess(IPv6, true);
        StopProcess(IPv4, true);
        StopProcess(Server, false);
        Folder.reset();
    }

private slots:
    void initTestCase() {
        qputenv("QT_FORCE_STDERR_LOGGING", "1");
        qputenv("FD_STEP", "1");

        Folder = std::make_unique<QTemporaryDir>();

        QVERIFY2(Folder->isValid(), qPrintable(Folder->errorString()));
        QDir Root(Folder->path());

        // temp dirs
        QVERIFY(Root.mkdir("database"));
        QVERIFY(Root.mkpath("v4/downloads"));
        QVERIFY(Root.mkpath("v6/downloads"));

        // Randomly generated file
        QRandomGenerator Generator(27000);
        QByteArray Source("BalloonJJbookkeeper");

        while (Source.size() < 16387)
            Source.append(char('a' + Generator.bounded(26)));

        // Used to verify.
        Expected = Source.toLower();
        Expected.replace('j', 'i');

        QVERIFY(WriteTestFile(Root.filePath("database/sample.txt"), Source));
        QVERIFY(WriteTestFile(Root.filePath("database/alpha.txt"), "apple"));

        QVERIFY(StartProgram(Server, "Server", Root.absolutePath()));
        QTRY_VERIFY_WITH_TIMEOUT(Output(Server).contains("Server started"), 5000);
        Server.readAll();

        QVERIFY(StartProgram(IPv4, "IPv4Client", Root.filePath("v4")));
        QVERIFY(SendCommand(IPv4, "connect"));

        QTRY_VERIFY_WITH_TIMEOUT(Output(IPv4).contains("Connected to server."), 5000);
        QTRY_VERIFY_WITH_TIMEOUT(Output(Server).contains("127.0.0.1"), 5000);
    }

    void init() {}
    void cleanup() {}
    void cleanupTestCase() {
        StopAll();
    }

    void TestList() {
        const QStringList ExpectedNames{"alpha.txt", "sample.txt"};
        QVERIFY(SendCommand(IPv4, "list"));
        QTRY_COMPARE_WITH_TIMEOUT(FileNames(IPv4), ExpectedNames, 5000);
    }

    void TestInfo() {
        QVERIFY(SendCommand(IPv4, "info sample.txt"));
        QTRY_VERIFY_WITH_TIMEOUT(HasSize(IPv4, Expected.size()), 5000);
    }

    void TestMissing_data() {
        QTest::addColumn<QByteArray>("Command");
        QTest::newRow("info") << QByteArray("info absent.txt");
        QTest::newRow("download") << QByteArray("download absent.txt");
    }

    void TestMissing() {
        QFETCH(QByteArray, Command);
        QVERIFY(SendCommand(IPv4, Command));

        QTRY_VERIFY_WITH_TIMEOUT(Output(IPv4).contains(MissingPattern), 2000);
        QVERIFY(FindFile(IPv4, "absent.txt").isEmpty());

        QVERIFY(SendCommand(IPv4, "info sample.txt"));
        QTRY_VERIFY_WITH_TIMEOUT(HasSize(IPv4, Expected.size()), 2000);
    }

    void TestDownload() {
        QVERIFY(SendCommand(IPv4, "download sample.txt"));
        QTRY_VERIFY_WITH_TIMEOUT(Output(IPv4).contains(SuccessPattern), 25000);

        QVERIFY(VerifyFile(IPv4));
    }

    void TestDualStack() {
        Server.readAll();
        QVERIFY(StartProgram(IPv6, "IPv6Client", Folder->filePath("v6")));
        QVERIFY(SendCommand(IPv6, "connect"));
        QTRY_VERIFY_WITH_TIMEOUT(Output(IPv6).contains("Connected to server."), 5000);
        QTRY_VERIFY_WITH_TIMEOUT(Output(Server).contains("\"::1\""), 5000);

        Server.readAll();
        Step("Start both downloads");
        QVERIFY(SendCommand(IPv4, "download sample.txt", false));
        QVERIFY(SendCommand(IPv6, "download sample.txt", false));

        QTRY_VERIFY_WITH_TIMEOUT(TransferActive(IPv4) && TransferActive(IPv6), 5000);
        QTRY_VERIFY_WITH_TIMEOUT(Output(IPv4).contains(SuccessPattern), 25000);
        QTRY_VERIFY_WITH_TIMEOUT(Output(IPv6).contains(SuccessPattern), 25000);
        QVERIFY(VerifyFile(IPv4));
        QVERIFY(VerifyFile(IPv6));
    }

    void TestDisconnect() {
        Server.readAll();

        QVERIFY(SendCommand(IPv4, "download sample.txt"));
        QTRY_VERIFY_WITH_TIMEOUT(TransferActive(IPv4), 25000);

        QTest::qWait(250);

        QVERIFY(TransferActive(IPv4));

        IPv4.readAll();
        Server.kill();

        QVERIFY(Server.waitForFinished(3000));

        QTRY_VERIFY_WITH_TIMEOUT(Output(IPv4).contains(LostPattern), 7000);
        QCOMPARE(IPv4.state(), QProcess::Running);

        QVERIFY(IPv4.write("quit\n") == 5);
        QVERIFY(IPv4.waitForFinished(5000));

        QCOMPARE(IPv4.exitStatus(), QProcess::NormalExit);
        QCOMPARE(IPv4.exitCode(), 0);

        QVERIFY(!Output(IPv4).contains(SuccessPattern));
        QVERIFY(ReadDownload(IPv4) != Expected);
    }
};

QTEST_GUILESS_MAIN(TestFastDownloader)
#include "tst_testfastdownloader.moc"