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

    static constexpr bool ENABLE_STEP = false;

    std::unique_ptr<QTemporaryDir> folder;
    QProcess server, ipv4, ipv6;
    QByteArray expected;

    const QRegularExpression missing{R"((?i)failed to retrieve file information|file (?:was )?not found|no such file|does not exist|error[^\r\n]*absent\.txt)"};
    const QRegularExpression lost{R"((?i)disconnect|connection (?:was )?(?:lost|closed|reset)|remote host closed|download (?:failed|aborted|interrupted)|error:)"};
    const QRegularExpression success{R"((?i)download (?:completed|finished|successful))"};

    static QString output(QProcess &process) {
        return QString::fromLocal8Bit(process.peek(128 * 1024));
    }

    static void step(const char *action) {
        if (!ENABLE_STEP)
            return;

        std::cout << "[Enter] " << action << std::endl;
        std::string line;
        std::getline(std::cin, line);
    }

    // dumps the output buffer, then types given command on stdin.
    static bool sendCommand(QProcess &client, const QByteArray &command, bool pause = true) {
        if (client.state() != QProcess::Running)
            return false;

        const QByteArray previous = client.readAll();

        if (!previous.isEmpty())
            qInfo().noquote() << previous;

        qInfo().noquote() << QFileInfo(client.program()).baseName() << ">" << command;

        if (pause)
            step("Send command");

        return client.write(command + '\n') == command.size() + 1;
    }

    bool startProgram(QProcess &process, const QString &name, const QString &workDir) {
        QDir root(QCoreApplication::applicationDirPath());
        const QString config = root.dirName();

        if (!root.cdUp() || !root.cdUp())
            return false;

        const QString path = root.filePath(name + "/" + config + "/" + name + ".exe");
        process.setWorkingDirectory(workDir);
        process.setProcessChannelMode(QProcess::MergedChannels);
        process.start(path);

        if (process.waitForStarted(3000))
            return true;

        qWarning().noquote() << path << process.errorString();
        return false;
    }

    static bool writeFile(const QString &path, const QByteArray &data) {
        QFile file(path);
        return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.flush();
    }

    static QString findFile(const QProcess &client, const QString &name) {
        QDirIterator files(client.workingDirectory(), QStringList{name}, QDir::Files, QDirIterator::Subdirectories);
        return files.hasNext() ? files.next() : QString();
    }

    static QByteArray downloaded(const QProcess &client) {
        const QString path = findFile(client, "sample.txt");
        if (path.isEmpty())
            return {};

        QFile file(path);
        return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    }

    bool transferActive(QProcess &client) {
        const QString peer = (&client == &ipv4) ? "127.0.0.1" : "\"::1\"";

        return output(server).contains(peer) && !output(client).contains(success) && !findFile(client, "sample.txt").isEmpty() && downloaded(client) != expected;
    }

    bool verifyFile(const QProcess &client) const {
        const QByteArray actual = downloaded(client);
        if (actual.size() != expected.size()) {
            qWarning() << "Expected bytes:" << expected.size() << ", but received:" << actual.size() << " in " << client.workingDirectory() << "\n";
            return false;
        }
        for (qsizetype i = 0; i < expected.size(); ++i) {
            if (actual[i] != expected[i]) {
                qWarning() << "First difference at offset" << i << "expected:" << expected[i] << "received:" << actual[i] << "\n";
                return false;
            }
        }
        return true;
    }

    // Regex for <anything>.txt, used to compare filenames
    static QStringList fileNames(QProcess &client) {
        static const QRegularExpression pattern(R"([A-Za-z0-9_.-]+\.txt\b)");
        auto matches = pattern.globalMatch(output(client));
        QStringList names;

        while (matches.hasNext())
            names.append(matches.next().captured());

        names.sort();

        return names;
    }

    // Regex that checks if arg size is in output
    static bool hasSize(QProcess &client, qint64 size) {
        const QRegularExpression number(QStringLiteral(R"(\b%1\b)").arg(size));
        const QString text = output(client);

        return text.contains("sample.txt") && text.contains(number);
    }

    static void stopProcess(QProcess &process, bool isClient) {
        if (process.state() != QProcess::NotRunning && isClient) {
            process.write("quit\n");
            process.waitForFinished(2000);
        }

        if (process.state() != QProcess::NotRunning) {
            process.kill();
            process.waitForFinished(3000);
        }

        if (process.isOpen()) {
            const QByteArray log = process.readAll();

            if (!log.isEmpty())
                qInfo().noquote() << QFileInfo(process.program()).baseName() << log;
        }
    }

    void stopAll() {
        stopProcess(ipv6, true);
        stopProcess(ipv4, true);
        stopProcess(server, false);
        folder.reset();
    }

private slots:
    void initTestCase() {
        qputenv("QT_FORCE_STDERR_LOGGING", "1");
        qputenv("FD_STEP", "1");

        folder = std::make_unique<QTemporaryDir>();

        QVERIFY2(folder->isValid(), qPrintable(folder->errorString()));
        QDir root(folder->path());

        // temp dirs
        QVERIFY(root.mkdir("database"));
        QVERIFY(root.mkpath("v4/downloads"));
        QVERIFY(root.mkpath("v6/downloads"));

        // Randomly generated file
        QRandomGenerator random(27000);
        QByteArray source("BalloonJJbookkeeper");

        while (source.size() < 16387)
            source.append(char('a' + random.bounded(26)));

        // Used to verify.
        expected = source.toLower();
        expected.replace('j', 'i');

        QVERIFY(writeFile(root.filePath("database/sample.txt"), source));
        QVERIFY(writeFile(root.filePath("database/alpha.txt"), "apple"));

        QVERIFY(startProgram(server, "Server", root.absolutePath()));
        QTRY_VERIFY_WITH_TIMEOUT(output(server).contains("Server started"), 5000);
        server.readAll();

        QVERIFY(startProgram(ipv4, "IPv4Client", root.filePath("v4")));
        QVERIFY(sendCommand(ipv4, "connect"));

        QTRY_VERIFY_WITH_TIMEOUT(output(ipv4).contains("Connected to server."), 5000);
        QTRY_VERIFY_WITH_TIMEOUT(output(server).contains("127.0.0.1"), 5000);
    }

    void init() {}
    void cleanup() {}
    void cleanupTestCase() {
        stopAll();
    }

    void testList() {
        const QStringList expectedNames{"alpha.txt", "sample.txt"};
        QVERIFY(sendCommand(ipv4, "list"));
        QTRY_COMPARE_WITH_TIMEOUT(fileNames(ipv4), expectedNames, 5000);
    }

    void testInfo() {
        QVERIFY(sendCommand(ipv4, "info sample.txt"));
        QTRY_VERIFY_WITH_TIMEOUT(hasSize(ipv4, expected.size()), 5000);
    }

    void testMissing_data() {
        QTest::addColumn<QByteArray>("command");
        QTest::newRow("info") << QByteArray("info absent.txt");
        QTest::newRow("download") << QByteArray("download absent.txt");
    }

    void testMissing() {
        QFETCH(QByteArray, command);
        QVERIFY(sendCommand(ipv4, command));

        QTRY_VERIFY_WITH_TIMEOUT(output(ipv4).contains(missing), 2000);
        QVERIFY(findFile(ipv4, "absent.txt").isEmpty());

        QVERIFY(sendCommand(ipv4, "info sample.txt"));
        QTRY_VERIFY_WITH_TIMEOUT(hasSize(ipv4, expected.size()), 2000);
    }

    void testDownload() {
        QVERIFY(sendCommand(ipv4, "download sample.txt"));
        QTRY_VERIFY_WITH_TIMEOUT(output(ipv4).contains(success), 25000);

        QVERIFY(verifyFile(ipv4));
    }

    void testDualStack() {
        server.readAll();
        QVERIFY(startProgram(ipv6, "IPv6Client", folder->filePath("v6")));
        QVERIFY(sendCommand(ipv6, "connect"));
        QTRY_VERIFY_WITH_TIMEOUT(output(ipv6).contains("Connected to server."), 5000);
        QTRY_VERIFY_WITH_TIMEOUT(output(server).contains("\"::1\""), 5000);

        server.readAll();
        step("Start both downloads");
        QVERIFY(sendCommand(ipv4, "download sample.txt", false));
        QVERIFY(sendCommand(ipv6, "download sample.txt", false));

        QTRY_VERIFY_WITH_TIMEOUT(transferActive(ipv4) && transferActive(ipv6), 5000);
        QTRY_VERIFY_WITH_TIMEOUT(output(ipv4).contains(success), 25000);
        QTRY_VERIFY_WITH_TIMEOUT(output(ipv6).contains(success), 25000);
        QVERIFY(verifyFile(ipv4));
        QVERIFY(verifyFile(ipv6));
    }

    void testServerDisconnect() {
        server.readAll();

        QVERIFY(sendCommand(ipv4, "download sample.txt"));
        QTRY_VERIFY_WITH_TIMEOUT(transferActive(ipv4), 25000);

        QTest::qWait(250);

        QVERIFY(transferActive(ipv4));

        ipv4.readAll();
        server.kill();

        QVERIFY(server.waitForFinished(3000));

        QTRY_VERIFY_WITH_TIMEOUT(output(ipv4).contains(lost), 7000);
        QCOMPARE(ipv4.state(), QProcess::Running);

        QVERIFY(ipv4.write("quit\n") == 5);
        QVERIFY(ipv4.waitForFinished(5000));

        QCOMPARE(ipv4.exitStatus(), QProcess::NormalExit);
        QCOMPARE(ipv4.exitCode(), 0);

        QVERIFY(!output(ipv4).contains(success));
        QVERIFY(downloaded(ipv4) != expected);
    }
};

QTEST_GUILESS_MAIN(TestFastDownloader)
#include "tst_testfastdownloader.moc"
