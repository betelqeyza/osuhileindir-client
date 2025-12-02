/*
 * osuhileindir.xyz Desktop Client - Updater
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#ifndef UPDATEWINDOW_H
#define UPDATEWINDOW_H

#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QWidget>

class UpdateManager;

class UpdateWindow : public QWidget
{
	Q_OBJECT

public:
	explicit UpdateWindow( const QString &currentVersion,
						   const QString &newVersion,
						   const QString &token,
						   QWidget *parent = nullptr );

private slots:
	void onManifestReceived( const QJsonArray &files, qint64 totalSize );
	void onDownloadProgress( int percentage, const QString &fileName );
	void onUpdateComplete();
	void onError( const QString &error );

private:
	void setupUI();
	QString formatSize( qint64 bytes );

	UpdateManager *m_updateManager;
	QLabel *m_titleLabel;
	QLabel *m_statusLabel;
	QProgressBar *m_progressBar;
	QLabel *m_fileLabel;

	QString m_currentVersion;
	QString m_newVersion;
};

#endif