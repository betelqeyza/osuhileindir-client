/*
 * osuhileindir.xyz Desktop Client
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QDesktopServices>
#include <QMainWindow>
#include <QStackedWidget>
#include <QStatusBar>

#include "appwindow.h"
#include "loginwindow.h"
#include "networkchecker.h"

class MainWindow : public QMainWindow
{
	Q_OBJECT

public:
	explicit MainWindow( QWidget *parent = nullptr );
	~MainWindow();

public slots:
	void handleProtocolUrl( const QString &url );

private slots:
	void onLoginSuccess( const QJsonObject &userData );
	void handleLogout();

private:
	void setupUI();
	void applyDarkTheme();
	void registerProtocolHandler();
	void setupNetworkChecker();

	NetworkChecker *m_networkChecker;
	QLabel *m_connectionStatus;
	QLabel *m_userIdLabel;
	QStackedWidget *m_stackedWidget;
	LoginWindow *m_loginWindow;
	AppWindow *m_appWindow;
	QWidget *m_loadingWidget;
	QString m_fontAwesomeFamily;
};

#endif	// MAINWINDOW_H
