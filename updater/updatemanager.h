/*
 * osuhileindir.xyz Desktop Client - Updater
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#ifndef UPDATEMANAGER_H
#define UPDATEMANAGER_H

#include <QFile>
#include <QJsonArray>
#include <QObject>
#include <QtNetwork/QNetworkAccessManager>

class UpdateManager : public QObject
{
	Q_OBJECT

public:
	explicit UpdateManager( QObject *parent = nullptr );

	void setToken( const QString &token );
	void fetchManifest( const QString &currentVersion, const QString &newVersion );
	void downloadFiles( const QJsonArray &files );
	void restartApplication();

signals:
	void manifestReceived( const QJsonArray &files, qint64 totalSize );
	void downloadProgress( int percentage, const QString &fileName );
	void updateComplete();
	void error( const QString &message );

private slots:
	void onManifestFinished( QNetworkReply *reply );
	void onFileDownloadProgress( qint64 received, qint64 total );
	void onFileDownloadFinished();

private:
	QNetworkAccessManager *m_manager;
	QJsonArray m_filesToDownload;
	int m_currentFileIndex;
	QFile *m_currentFile;
	QString m_tempDir;
	QString m_token;
	qint64 m_totalBytes;
	qint64 m_downloadedBytes;

	void downloadNextFile();
	bool verifyHash( const QString &filePath, const QString &expectedHash );
	void applyUpdates();
};

#endif