#include "saleoutbox.h"

#include "apiclient.h"

#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJSValue>
#include <QJsonDocument>
#include <QSaveFile>
#include <QStandardPaths>

namespace nhc {

namespace {
const auto kItems = QStringLiteral("items");
const auto kRejected = QStringLiteral("rejected");
const auto kSeq = QStringLiteral("seq");
}  // namespace

SaleOutbox::SaleOutbox(ApiClient* api, QObject* parent) : QObject(parent), m_api(api) {
    m_timer.setInterval(20000);
    connect(&m_timer, &QTimer::timeout, this, &SaleOutbox::flush);
    m_timer.start();
    connect(m_api, &ApiClient::connectionStateChanged, this, [this] {
        if (m_api->connectionState() == ApiClient::Online) flush();
    });
    // A refreshed session (new tokens) is a good moment to retry too.
    connect(m_api, &ApiClient::tokensChanged, this, &SaleOutbox::flush);
}

void SaleOutbox::setScope(const QString& serverUrl) {
    const QByteArray h = QCryptographicHash::hash(serverUrl.toUtf8(), QCryptographicHash::Sha256).toHex().left(16);
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dir);
    m_path = dir + QStringLiteral("/pos-outbox-") + QString::fromLatin1(h) + QStringLiteral(".json");
    load();
    emit changed();
}

void SaleOutbox::load() {
    m_items = {};
    m_rejected = {};
    m_seq = 0;
    QFile f(m_path);
    if (!f.open(QIODevice::ReadOnly)) return;
    const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    m_items = o.value(kItems).toArray();
    m_rejected = o.value(kRejected).toArray();
    m_seq = o.value(kSeq).toInt();
}

void SaleOutbox::save() const {
    if (m_path.isEmpty()) return;
    // Written atomically: a power cut while saving never leaves a half-written queue.
    QSaveFile f(m_path);
    if (!f.open(QIODevice::WriteOnly)) return;
    const QJsonObject o{{kItems, m_items}, {kRejected, m_rejected}, {kSeq, m_seq}};
    f.write(QJsonDocument(o).toJson(QJsonDocument::Compact));
    f.commit();
}

QString SaleOutbox::enqueue(const QString& path, const QVariant& body, const QString& idempotencyKey,
                            const QString& sessionId, const QString& registerCode, const QString& total,
                            const QString& currency) {
    QVariant v = body;
    if (v.metaType() == QMetaType::fromType<QJSValue>()) v = v.value<QJSValue>().toVariant();
    const QJsonObject b = QJsonValue::fromVariant(v).toObject();
    if (b.isEmpty() || idempotencyKey.isEmpty()) return QString();
    ++m_seq;
    const QString ref = QStringLiteral("HL-%1-%2").arg(registerCode).arg(m_seq);
    m_items.append(QJsonObject{{QStringLiteral("ref"), ref},
                               {QStringLiteral("path"), path},
                               {QStringLiteral("body"), b},
                               {QStringLiteral("key"), idempotencyKey},
                               {QStringLiteral("session_id"), sessionId},
                               {QStringLiteral("total"), total},
                               {QStringLiteral("currency"), currency},
                               {QStringLiteral("recorded_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate)}});
    save();
    emit changed();
    return ref;
}

int SaleOutbox::countForSession(const QString& sessionId) const {
    int n = 0;
    for (const auto& it : m_items)
        if (it.toObject().value(QStringLiteral("session_id")).toString() == sessionId) ++n;
    return n;
}

void SaleOutbox::dismissRejected(int index) {
    if (index < 0 || index >= m_rejected.size()) return;
    m_rejected.removeAt(index);
    save();
    emit changed();
}

void SaleOutbox::flush() {
    if (m_flushing || m_items.isEmpty() || !m_api->hasSession()) return;
    m_flushing = true;
    emit changed();
    sendNext();
}

void SaleOutbox::sendNext() {
    if (m_items.isEmpty()) {
        m_flushing = false;
        emit changed();
        return;
    }
    const QJsonObject it = m_items.first().toObject();
    ApiClient::Request r;
    r.method = "POST";
    r.path = it.value(QStringLiteral("path")).toString();
    r.body = it.value(QStringLiteral("body")).toObject();   // same body, same bytes: same request hash
    r.idempotencyKey = it.value(QStringLiteral("key")).toString();
    m_api->request(r, [this, it](const ApiResult& res) {
        const QString ref = it.value(QStringLiteral("ref")).toString();
        if (res.ok) {
            m_items.removeFirst();
            save();
            const QString number = res.data.toObject().value(QStringLiteral("receipt")).toObject()
                                       .value(QStringLiteral("number")).toString();
            emit synced(ref, number);
            emit changed();
            sendNext();
            return;
        }
        // Still unreachable, server busy, request still running or session to renew:
        // keep the sale and try again later, with the same key.
        const bool retryLater = res.network || res.uncertain || res.status == 0 || res.status >= 500 ||
                                res.status == 401 || res.status == 429 ||
                                res.errorCode == QLatin1String("request_in_progress");
        if (retryLater) {
            m_flushing = false;
            emit changed();
            return;
        }
        // Refused for good (session closed, product removed, ...): kept for review.
        QJsonObject rej = it;
        rej.insert(QStringLiteral("error_code"), res.errorCode);
        rej.insert(QStringLiteral("error_message"), res.message);
        rej.insert(QStringLiteral("refused_at"), QDateTime::currentDateTimeUtc().toString(Qt::ISODate));
        m_rejected.append(rej);
        m_items.removeFirst();
        save();
        emit rejectedAdded(ref, res.errorCode);
        emit changed();
        sendNext();
    });
}

}  // namespace nhc
