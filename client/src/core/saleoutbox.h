// Offline till sales (3.2.0).
//
// When the server cannot be reached, Nhill POS keeps selling: a plain sale (no
// invoice, no promo code, no discount, no supervisor approval) is written to a
// local queue with the idempotency key it was first sent with, and replayed
// automatically when the connection comes back. The server applies each queued
// sale exactly once (same key, same request body), so a sale whose first attempt
// actually reached the server is never recorded twice.
//
// A queued sale that the server refuses on replay (for example the cash session
// was closed elsewhere, or a product was deactivated) is kept in a "to review"
// list for the supervisor; nothing is silently dropped.
//
// The queue is stored in the application data folder, one file per server
// address. It holds sale contents only (products, quantities, payments), never
// tokens or passwords.
#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QObject>
#include <QTimer>
#include <QVariant>

namespace nhc {

class ApiClient;

class SaleOutbox : public QObject {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int rejectedCount READ rejectedCount NOTIFY changed)
    Q_PROPERTY(QVariantList rejected READ rejected NOTIFY changed)
    Q_PROPERTY(bool syncing READ syncing NOTIFY changed)

public:
    explicit SaleOutbox(ApiClient* api, QObject* parent = nullptr);

    int count() const { return int(m_items.size()); }
    int rejectedCount() const { return int(m_rejected.size()); }
    QVariantList rejected() const { return m_rejected.toVariantList(); }
    bool syncing() const { return m_flushing; }

    // Stores a sale request for later; returns the local reference shown to the cashier
    // ("HL-<register>-<n>"). `body` must be the exact body that was sent the first time.
    Q_INVOKABLE QString enqueue(const QString& path, const QVariant& body, const QString& idempotencyKey,
                                const QString& sessionId, const QString& registerCode, const QString& total,
                                const QString& currency);
    // Sales still waiting for a given cash session (the session cannot be closed before).
    Q_INVOKABLE int countForSession(const QString& sessionId) const;
    // Sends the queued sales now, oldest first (also runs on a timer and when the
    // connection comes back).
    Q_INVOKABLE void flush();
    // Removes a refused sale from the review list once a supervisor has handled it.
    Q_INVOKABLE void dismissRejected(int index);

    // One queue per server address (set by AppContext).
    void setScope(const QString& serverUrl);

signals:
    void changed();
    void synced(const QString& localRef, const QString& number);
    void rejectedAdded(const QString& localRef, const QString& errorCode);

private:
    void load();
    void save() const;
    void sendNext();

    ApiClient* m_api;
    QString m_path;
    QJsonArray m_items;
    QJsonArray m_rejected;
    int m_seq = 0;
    bool m_flushing = false;
    QTimer m_timer;
};

}  // namespace nhc
