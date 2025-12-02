/*
 * osuhileindir.xyz Desktop Client
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#ifndef LOGINWINDOW_H
#define LOGINWINDOW_H

#include <QJsonObject>
#include <QLabel>
#include <QPushButton>
#include <QTcpServer>
#include <QTimer>
#include <QWidget>
#include "apimanager.h"

class LoginWindow : public QWidget
{
	Q_OBJECT

public:
	explicit LoginWindow( QWidget *parent = nullptr );
	~LoginWindow();
	void resetUI();
	void suppressNextTimeoutMessage();

signals:
	void loginSuccess( const QJsonObject &userData );

private slots:
	void startDiscordLogin();
	void checkAuthStatus();
	void onNewConnection();

private:
	void setupUI();
	void startLocalCallbackServer();
	void stopLocalCallbackServer();

	QLabel *m_titleLabel;
	QLabel *m_subtitleLabel;
	QLabel *m_infoLabel;
	QPushButton *m_discordButton;

	QTimer *m_authCheckTimer;
	ApiManager *m_apiManager;
	quint16 m_callbackPort = 5500;
	QTcpServer *m_server = nullptr;
	QString m_fontAwesomeFamily;
	QString m_fontAwesomeBrandingFamily;
	bool m_suppressTimeoutMessage = false;
};

#endif	// LOGINWINDOW_H
