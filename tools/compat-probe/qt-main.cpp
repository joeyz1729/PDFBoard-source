// Tiny Qt/OS probe; synthetic input is not a hardware-touch acceptance test.
#include <QApplication>
#include <QWidget>
#include <QPainter>
#include <QMouseEvent>
#include <QImage>
#include <QTimer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QSslSocket>
#include <QSysInfo>
#include <QFontDatabase>
#include <QFontInfo>
#include <QRawFont>
#include <QScreen>
#include <cstdio>
#include "../../src/core/UBWindowsPlatform.h"

static bool testPlatformPolicy()
{
    struct Case { int build; const char* input; const char* expected; };
    const Case cases[] = {
        {14392, "", ""},
        {14393, "", "windows:fontengine=gdi:dpiawareness=2"},
        {15062, "windows", "windows:fontengine=gdi:dpiawareness=2"},
        {15063, "windows", "windows:fontengine=gdi"},
        {17134, "windows", "windows:fontengine=gdi"},
        {17763, "", ""},
        {22631, "windows", "windows"},
        {15063, "offscreen", "offscreen"},
        {14393, "windows:fontengine=directwrite", "windows:fontengine=directwrite:dpiawareness=2"},
        {15063, "windows:nodirectwrite", "windows:nodirectwrite"},
        {15063, "windows:fontengine=native", "windows:fontengine=native"},
        {15063, "windows:fontengine=freetype", "windows:fontengine=freetype"},
        {15063, "windows:dpiawareness=2", "windows:dpiawareness=2:fontengine=gdi"},
        {15063, "windows:dpiawareness=2:fontengine=directwrite", "windows:dpiawareness=2:fontengine=directwrite"},
        {14393, "windows:dpiawareness=1", "windows:dpiawareness=1:fontengine=gdi"},
        {14393, "windows:fontengine=gdi:dpiawareness=2", "windows:fontengine=gdi:dpiawareness=2"},
        {15063, "windows;offscreen", "windows;offscreen"},
        {15063, "windows:fontengine=gdi", "windows:fontengine=gdi"}
    };
    bool passed = true;
    for (const auto& c : cases) {
        const auto actual = UBWindowsPlatform::optionsForBuild(c.build, c.input);
        const bool ok = actual == c.expected
            && UBWindowsPlatform::optionsForBuild(c.build, actual) == actual;
        std::fprintf(stdout, "platform build=%d input=%s passed=%s\n", c.build, c.input, ok ? "true" : "false");
        passed &= ok;
    }
    return passed;
}

class ProbeWindow : public QWidget
{
public:
    int clicks = 0;
    void paintEvent(QPaintEvent*) override
    {
        QPainter painter(this);
        painter.fillRect(rect(), QColor("#fffaf0"));
        painter.setPen(QPen(Qt::black, 3));
        painter.drawLine(30, 70, 250, 150);
        painter.drawEllipse(QRect(280, 50, 150, 100));
        painter.drawText(QPoint(30, 30), QStringLiteral("PDFBoard Qt compatibility probe"));
        painter.setFont(QFont(QStringLiteral("Microsoft YaHei UI"), 18));
        painter.drawText(QPoint(30, 220), QStringLiteral("\u4e2d\u6587\u4e66\u5199 \u52a0\u9875 \u4fdd\u5b58"));
    }
    void mousePressEvent(QMouseEvent* event) override
    {
        if (event->button() == Qt::LeftButton) ++clicks;
        event->accept();
    }
};

int main(int argc, char** argv)
{
    bool rawPlatform = false;
    for (int i = 1; i < argc; ++i) {
        if (QByteArray(argv[i]) == "--test-platform-policy")
            return testPlatformPolicy() ? 0 : 1;
        rawPlatform |= QByteArray(argv[i]) == "--raw-platform";
    }
    if (!rawPlatform) UBWindowsPlatform::prepare();
    QApplication app(argc, argv);
    ProbeWindow window;
    window.setWindowTitle(QStringLiteral("PDFBoard compatibility test"));
    window.resize(640, 480);
    window.show();
    QJsonObject result;
    result["qtBuild"] = QT_VERSION_STR;
    result["qtRuntime"] = qVersion();
    result["os"] = QSysInfo::prettyProductName();
    result["kernel"] = QSysInfo::kernelVersion();
    result["platform"] = QGuiApplication::platformName();
    result["platformOptions"] = QString::fromLatin1(qgetenv("QT_QPA_PLATFORM"));
    result["sslAvailable"] = QSslSocket::supportsSsl();
    result["sslRuntime"] = QSslSocket::sslLibraryVersionString();
    const QFont chineseFont(QStringLiteral("Microsoft YaHei UI"), 18);
    const auto rawFont = QRawFont::fromFont(chineseFont);
    const auto glyphs = rawFont.glyphIndexesForString(QStringLiteral("\u4e2d\u6587\u4e66\u5199\u52a0\u9875\u4fdd\u5b58"));
    bool chineseGlyphs = rawFont.isValid() && glyphs.size() == 8;
    for (quint32 glyph : glyphs) chineseGlyphs &= glyph != 0;
    result["fontFamilies"] = QFontDatabase::families().size();
    result["requestedChineseFontPresent"] = QFontDatabase::families().contains(QStringLiteral("Microsoft YaHei UI"));
    result["resolvedChineseFont"] = QFontInfo(chineseFont).family();
    result["chineseGlyphs"] = chineseGlyphs;
    const bool fontsAvailable = result["requestedChineseFontPresent"].toBool()
        && !QFontInfo(chineseFont).family().isEmpty();
    result["screenLogicalWidth"] = window.screen()->geometry().width();
    result["screenLogicalHeight"] = window.screen()->geometry().height();
    result["screenDevicePixelRatio"] = window.screen()->devicePixelRatio();
    QTcpServer server;
    QTcpSocket client;
    bool finished = false;
    const auto finish = [&](bool networkOk) {
        if (finished) return;
        finished = true;
        QMouseEvent press(QEvent::MouseButtonPress, QPointF(20, 20), QPointF(window.mapToGlobal(QPoint(20, 20))),
            Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
        QApplication::sendEvent(&window, &press);
        result["syntheticMousePress"] = window.clicks == 1;
        QImage image(window.size(), QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        window.render(&image);
        result["widgetPaint"] = image.pixelColor(500, 400) == QColor("#fffaf0");
        const auto args = app.arguments();
        const int imageOption = args.indexOf(QStringLiteral("--render-to"));
        if (imageOption >= 0 && imageOption + 1 < args.size())
            result["renderSaved"] = image.save(args.at(imageOption + 1));
        result["loopbackTcp"] = networkOk;
        result["hardwareInputTested"] = false;
        const QByteArray json = QJsonDocument(result).toJson();
        std::fwrite(json.constData(), 1, size_t(json.size()), stdout);
        std::fflush(stdout);
        const bool passed = networkOk && window.clicks == 1 && result["widgetPaint"].toBool()
            && result["sslAvailable"].toBool() && chineseGlyphs && fontsAvailable;
        app.exit(passed ? 0 : 1);
    };
    QObject::connect(&server, &QTcpServer::newConnection, &app, [&] {
        auto socket = server.nextPendingConnection();
        QObject::connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        socket->write("pdfboard-local-probe");
        socket->disconnectFromHost();
    });
    QByteArray received;
    QObject::connect(&client, &QTcpSocket::readyRead, &app, [&] {
        received += client.readAll();
        if (received.size() >= QByteArray("pdfboard-local-probe").size())
            finish(received == QByteArray("pdfboard-local-probe"));
    });
    QTimer::singleShot(8000, &app, [&] { finish(received == QByteArray("pdfboard-local-probe")); });
    if (server.listen(QHostAddress::LocalHost, 0))
        client.connectToHost(QHostAddress::LocalHost, server.serverPort());
    else
        QTimer::singleShot(0, &app, [&] { finish(false); });
    return app.exec();
}
