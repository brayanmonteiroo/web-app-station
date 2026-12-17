// SPDX-License-Identifier: MIT
#include "FaviconService.h"

#include "Paths.h"
#include "WebAppManager.h"

#include <QDebug>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QIcon>
#include <QImage>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QSslCertificate>
#include <QSslConfiguration>
#include <QSslSocket>
#include <QTemporaryFile>
#include <QUrl>
#include <QtConcurrent>

#include <algorithm>

namespace {

constexpr int kHttpTimeoutMs = 5000;

QSslConfiguration systemSslConfig()
{
    QSslConfiguration cfg = QSslConfiguration::defaultConfiguration();
    if (!cfg.caCertificates().isEmpty()) {
        return cfg;
    }
    // AppImage buildado no Fedora 40 usa OPENSSLDIR=/etc/pki/tls; no Debian,
    // Ubuntu e Tuxedo OS os CAs ficam em /etc/ssl/certs/ca-certificates.crt.
    static const QStringList caPaths = {
        QStringLiteral("/etc/ssl/certs/ca-certificates.crt"),
        QStringLiteral("/etc/pki/tls/certs/ca-bundle.crt"),
        QStringLiteral("/etc/pki/ca-trust/extracted/pem/tls-ca-bundle.pem"),
        QStringLiteral("/etc/ssl/ca-bundle.pem"),
    };
    for (const QString &path : caPaths) {
        if (!QFileInfo::exists(path)) {
            continue;
        }
        const QList<QSslCertificate> certs =
            QSslCertificate::fromPath(path, QSsl::Pem);
        if (!certs.isEmpty()) {
            cfg.setCaCertificates(certs);
            break;
        }
    }
    return cfg;
}

QNetworkRequest makeRequest(const QUrl &url)
{
    QNetworkRequest req(url);
    req.setTransferTimeout(kHttpTimeoutMs);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setSslConfiguration(systemSslConfig());
    req.setHeader(
        QNetworkRequest::UserAgentHeader,
        QStringLiteral("Mozilla/5.0 (X11; Linux x86_64) WebAppStation/1.1"));
    return req;
}

QString extractAttr(const QString &tag, const QString &attrName)
{
    const QRegularExpression re(
        QStringLiteral(R"re(\b%1\s*=\s*(?:"([^"]*)"|'([^']*)'|([^\s>]+)))re")
            .arg(attrName),
        QRegularExpression::CaseInsensitiveOption);
    const QRegularExpressionMatch m = re.match(tag);
    if (!m.hasMatch()) {
        return {};
    }
    if (!m.captured(1).isEmpty()) {
        return m.captured(1);
    }
    if (!m.captured(2).isEmpty()) {
        return m.captured(2);
    }
    return m.captured(3);
}

} // namespace

QStringList FaviconService::extractHtmlIconCandidates(const QString &html)
{
    QStringList out;

    // 1) <link ... rel="...icon..." ... href="..."> (qualquer ordem de atributos)
    const QRegularExpression linkTagRe(
        QStringLiteral(R"re(<link\b[^>]*>)re"),
        QRegularExpression::CaseInsensitiveOption);
    auto linkIt = linkTagRe.globalMatch(html);
    while (linkIt.hasNext()) {
        const QString tag = linkIt.next().captured(0);
        const QString rel = extractAttr(tag, QStringLiteral("rel")).toLower();
        if (rel.contains(QStringLiteral("icon"))) {
            const QString href = extractAttr(tag, QStringLiteral("href"));
            if (!href.isEmpty()) {
                out.append(href);
            }
        }
    }

    // 2) <meta name="msapplication-*" content="..."> e <meta property="og:image" content="...">
    static const QStringList msMetaNames = {
        QStringLiteral("msapplication-tileimage"),
        QStringLiteral("msapplication-square310x310logo"),
        QStringLiteral("msapplication-square150x150logo"),
        QStringLiteral("msapplication-square70x70logo"),
    };
    const QRegularExpression metaTagRe(
        QStringLiteral(R"re(<meta\b[^>]*>)re"),
        QRegularExpression::CaseInsensitiveOption);
    auto metaIt = metaTagRe.globalMatch(html);
    while (metaIt.hasNext()) {
        const QString tag = metaIt.next().captured(0);
        const QString name = extractAttr(tag, QStringLiteral("name")).toLower();
        const QString prop =
            extractAttr(tag, QStringLiteral("property")).toLower();
        if (msMetaNames.contains(name)
            || prop == QStringLiteral("og:image")) {
            const QString content =
                extractAttr(tag, QStringLiteral("content"));
            if (!content.isEmpty()) {
                out.append(content);
            }
        }
    }

    return out;
}

FaviconService::FaviconService(QObject *parent)
    : QObject(parent)
{
}

void FaviconService::setBusy(bool busy)
{
    if (m_busy == busy) {
        return;
    }
    m_busy = busy;
    Q_EMIT busyChanged();
}

QString FaviconService::guessThemeIcon(const QString &url) const
{
    const QUrl parsed(url);
    if (!parsed.isValid()) {
        return {};
    }
    QString host = parsed.host().toLower();
    if (host.startsWith(QStringLiteral("www."))) {
        host = host.mid(4);
    }
    const QStringList parts = host.split(QLatin1Char('.'), Qt::SkipEmptyParts);
    if (parts.isEmpty()) {
        return {};
    }

    QString subdomain;
    QString domain = parts.first();
    if (parts.size() >= 3) {
        subdomain = parts.first();
        domain = parts.at(parts.size() - 2);
    }

    QStringList candidates;
    if (domain == QStringLiteral("google") && !subdomain.isEmpty()) {
        if (subdomain == QStringLiteral("mail")) {
            candidates << QStringLiteral("web-google-gmail");
        } else {
            candidates << QStringLiteral("web-google-%1").arg(subdomain);
        }
    } else if (domain == QStringLiteral("gmail")) {
        candidates << QStringLiteral("web-google-gmail");
    } else if (domain == QStringLiteral("youtube")) {
        candidates << QStringLiteral("web-google-youtube");
    }
    candidates << QStringLiteral("web-%1").arg(domain);
    candidates << domain;

    for (const QString &candidate : candidates) {
        if (!candidate.isEmpty() && QIcon::hasThemeIcon(candidate)) {
            return candidate;
        }
    }
    return {};
}

QString FaviconService::persistIcon(const QString &tempPath,
                                    const QString &appName) const
{
    Paths::ensureUserDirs();
    QString safe;
    for (QChar c : appName) {
        if (c.isLetter()) {
            safe.append(c);
        }
    }
    if (safe.isEmpty()) {
        safe = QStringLiteral("webapp");
    }
    const QString dest =
        QDir(Paths::iconsDir()).filePath(safe + QStringLiteral(".png"));
    QFile::remove(dest);
    if (!QFile::copy(tempPath, dest)) {
        return tempPath;
    }
    QFile::setPermissions(dest,
                          QFileDevice::ReadOwner | QFileDevice::WriteOwner
                              | QFileDevice::ReadGroup | QFileDevice::ReadOther);
    return dest;
}

void FaviconService::selectIcon(const QString &path)
{
    m_selectedPath = path;
    Q_EMIT iconSelected(path);
}

QByteArray FaviconService::fetchUrlWithCurl(const QString &url)
{
    QProcess proc;
    proc.setProcessEnvironment(WebAppManager::cleanHostEnvironment());
    proc.start(QStringLiteral("curl"),
               {QStringLiteral("-fsSL"),
                QStringLiteral("--max-time"),
                QStringLiteral("5"),
                QStringLiteral("--max-redirs"),
                QStringLiteral("5"),
                QStringLiteral("-A"),
                QStringLiteral(
                    "Mozilla/5.0 (X11; Linux x86_64) WebAppStation/1.1"),
                url});
    if (!proc.waitForStarted(2000)) {
        qWarning() << "FaviconService: curl não disponível no host:"
                   << proc.errorString();
        return {};
    }
    if (!proc.waitForFinished(kHttpTimeoutMs + 2000)) {
        proc.kill();
        proc.waitForFinished(1000);
        return {};
    }
    if (proc.exitStatus() != QProcess::NormalExit || proc.exitCode() != 0) {
        const QByteArray err = proc.readAllStandardError().trimmed();
        if (!err.isEmpty()) {
            qWarning() << "FaviconService: curl falhou para" << url << ":"
                       << err;
        }
        return {};
    }
    return proc.readAllStandardOutput();
}

namespace {

QByteArray fetchUrlBytes(const QUrl &url, QNetworkAccessManager &nam)
{
    // Se o backend TLS do Qt falhou (ex.: OpenSSL do AppImage no Debian/Tuxedo),
    // usa direto o curl do host com ambiente limpo (mesma abordagem do Mint).
    const bool useQt =
        url.scheme() != QLatin1String("https") || QSslSocket::supportsSsl();
    if (useQt) {
        QEventLoop loop;
        QNetworkReply *reply = nam.get(makeRequest(url));
        QObject::connect(reply, &QNetworkReply::finished, &loop,
                         &QEventLoop::quit);
        loop.exec();
        const auto err = reply->error();
        const QString errStr = reply->errorString();
        QByteArray data;
        if (err == QNetworkReply::NoError) {
            data = reply->readAll();
        }
        reply->deleteLater();
        if (err == QNetworkReply::NoError && !data.isEmpty()) {
            return data;
        }
        if (err != QNetworkReply::NoError) {
            qWarning() << "FaviconService: Qt Network falhou para"
                       << url.toString() << ":" << errStr
                       << "(tentando fallback via curl do host)";
        }
    }
    return FaviconService::fetchUrlWithCurl(url.toString());
}

} // namespace

void FaviconService::findIcons(const QString &url)
{
    if (m_busy) {
        return;
    }
    setBusy(true);

    const QString target = url.trimmed();
    auto *watcher = new QFutureWatcher<QVariantList>(this);
    connect(watcher, &QFutureWatcher<QVariantList>::finished, this,
            [this, watcher]() {
                const QVariantList icons = watcher->result();
                watcher->deleteLater();
                setBusy(false);
                Q_EMIT iconsFound(icons);
            });

    watcher->setFuture(QtConcurrent::run([target]() -> QVariantList {
        QVariantList results;
        QUrl base(target);
        if (!base.scheme().startsWith(QStringLiteral("http"))) {
            base = QUrl(QStringLiteral("http://") + target);
        }
        if (!base.isValid()) {
            return results;
        }

        QNetworkAccessManager nam;
        const QByteArray htmlBytes = fetchUrlBytes(base, nam);
        const QString html = QString::fromUtf8(htmlBytes);

        QStringList candidates =
            FaviconService::extractHtmlIconCandidates(html);
        candidates.append(QStringLiteral("/favicon.ico"));
        candidates.append(
            QStringLiteral("https://www.google.com/s2/favicons?sz=64&domain=%1")
                .arg(base.host()));

        QSet<QString> seen;
        for (QString link : candidates) {
            if (link.startsWith(QStringLiteral("//"))) {
                link = base.scheme() + QLatin1Char(':') + link;
            } else if (link.startsWith(QLatin1Char('/'))) {
                link = base.scheme() + QStringLiteral("://") + base.host()
                    + link;
            } else if (!link.contains(QStringLiteral("://"))) {
                link = base.resolved(QUrl(link)).toString();
            }
            if (seen.contains(link)) {
                continue;
            }
            seen.insert(link);

            const QByteArray data = fetchUrlBytes(QUrl(link), nam);
            if (data.isEmpty()) {
                continue;
            }

            QImage image;
            if (!image.loadFromData(data)) {
                continue;
            }
            if (image.height() > 256) {
                image = image.scaled(256, 256, Qt::KeepAspectRatio,
                                     Qt::SmoothTransformation);
            }

            QTemporaryFile tmp(
                QDir::temp().filePath(QStringLiteral("was-icon-XXXXXX.png")));
            tmp.setAutoRemove(false);
            if (!tmp.open()) {
                continue;
            }
            image.save(&tmp, "PNG");
            tmp.close();

            QVariantMap entry;
            entry.insert(QStringLiteral("path"), tmp.fileName());
            entry.insert(QStringLiteral("width"), image.width());
            entry.insert(QStringLiteral("height"), image.height());
            entry.insert(QStringLiteral("origin"), link);
            results.append(entry);
            if (results.size() >= 8) {
                break;
            }
        }

        std::sort(results.begin(), results.end(),
                  [](const QVariant &a, const QVariant &b) {
                      return a.toMap().value(QStringLiteral("height")).toInt()
                          > b.toMap()
                                .value(QStringLiteral("height"))
                                .toInt();
                  });
        return results;
    }));
}
