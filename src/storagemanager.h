/*
 * osuhileindir.xyz Desktop Client
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#ifndef STORAGEMANAGER_H
#define STORAGEMANAGER_H

#include <QJsonObject>
#include <QString>

class StorageManager
{
public:
	static QString getAppDataPath();

	static bool saveToken( const QString &token );
	static QString loadToken();
	static void clearToken();

	static void setUserData( const QJsonObject &userData );
	static QJsonObject getUserData();
	static void clearUserData();
	static bool hasUserData();

private:
	static QJsonObject m_cachedUserData;
	static QString getKey();
	static QByteArray encryptToken( const QString &token );
	static QString decryptToken( const QByteArray &encrypted );
};

#endif	// STORAGEMANAGER_H