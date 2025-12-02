/*
 * osuhileindir.xyz Desktop Client
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#ifndef NETWORKCHECKER_H
#define NETWORKCHECKER_H

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>
#include <QTimer>

class NetworkChecker : public QObject
{
	Q_OBJECT

public:
	explicit NetworkChecker( QObject *parent = nullptr );
	void checkConnection();
	bool isConnected() const { return m_isConnected; }
	void setUserData( const QJsonObject &userData );

signals:
	void connectionStatusChanged( bool connected );
	void connectionLost();
	void connectionRestored();
	void updateRequired( const QString &version, const QString &downloadUrl );
	void updateAvailable( const QString &version, const QString &downloadUrl );
	void subscriptionExpired();

private slots:
	void onCheckFinished( QNetworkReply *reply );

private:
	QNetworkAccessManager *m_manager;
	bool m_isConnected;
	QTimer *m_recheckTimer;
	QJsonObject m_userData;
};

#endif	// NETWORKCHECKER_H