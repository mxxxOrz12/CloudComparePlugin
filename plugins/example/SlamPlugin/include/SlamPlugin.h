
#pragma once
#include "ccStdPluginInterface.h"

#include <QProgressDialog>
#include <iostream>


class SlamProcessThread;

class SlamPlugin : public QObject
    , public ccStdPluginInterface
{
	Q_OBJECT
	Q_INTERFACES(ccPluginInterface ccStdPluginInterface)

	Q_PLUGIN_METADATA(IID "cccorp.cloudcompare.plugin.SlamPlugin" FILE "../info.json")

  public:
	explicit SlamPlugin(QObject* parent = nullptr);
	~SlamPlugin() override;

	// Inherited from ccStdPluginInterface
	void            onNewSelection(const ccHObject::Container& selectedEntities) override;
	QList<QAction*> getActions() override;

  private slots:
	void doAction();
	void onCancelled();
	void onSlamFinished(bool success, const QString& message);
	void onResultsReady(ccHObject* pointCloud, ccHObject* trajectory);

  private:
	QAction*           m_action;
	QProgressDialog*   m_progressDialog;
	SlamProcessThread* m_processThread;
};
