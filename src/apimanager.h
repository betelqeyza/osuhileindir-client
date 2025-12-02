/*
 * osuhileindir.xyz Desktop Client
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#ifndef APIMANAGER_H
#define APIMANAGER_H

#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QObject>

class ApiManager : public QObject
{
	Q_OBJECT

public:
	explicit ApiManager( QObject *parent = nullptr );
	~ApiManager();

	QString getDiscordAuthUrl() const;
	QString getDesktopBridgeUrl() const;
	void getUserProfile( const QString &token );
	void getUserProfileSync( const QString &token, QJsonObject &outUser, QString &outError );

signals:
	void profileReceived( const QJsonObject &userData );
	void errorOccurred( const QString &error );

private slots:
	void onProfileReplyFinished();

private:
	QNetworkAccessManager *m_networkManager;
	const QString m_apiBaseUrl;
};

#endif	// APIMANAGER_H
