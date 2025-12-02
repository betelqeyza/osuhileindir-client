/*
 * osuhileindir.xyz Desktop Client
 * Copyright (C) 2025 osuhileindir.xyz
 * Licensed under GPL-3.0
 */

#ifndef APPWINDOW_H
#define APPWINDOW_H

#include <QCheckBox>
#include <QComboBox>
#include <QJsonObject>
#include <QLabel>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPushButton>
#include <QSpinBox>
#include <QWidget>

class QVBoxLayout;

class AppWindow : public QWidget
{
	Q_OBJECT

public:
	explicit AppWindow( const QJsonObject &userData, QWidget *parent = nullptr );
	~AppWindow();

signals:
	void logoutRequested();

private slots:
	void launchCheat();
	void showSettings();
	void openWebProfile();
	void onAvatarDownloaded( QNetworkReply *reply );

protected:
	bool eventFilter( QObject *obj, QEvent *event ) override;

private:
	void setupUI();
	void createFeatureCard( QVBoxLayout *layout,
							int iconCode,
							const QString &name,
							const QString &desc );
	void loadAvatar();
	void onFeatureClicked( const QString &featureName );
	void sendLastLogin();

	QJsonObject m_userData;
	QLabel *m_usernameLabel;
	QLabel *m_subscriptionLabel;
	QLabel *m_avatarLabel;
	QNetworkAccessManager *m_networkManager;
	QMap<QString, bool> m_featureStatus;
	QMap<QString, QLabel *> m_statusLabels;
	bool m_autoUpdate;
	int m_injectionDelay;
	int m_injectiontype;
	QString m_theme;
};

#endif	// APPWINDOW_H
