
#pragma once

#include "ccStdPluginInterface.h"

#include <ccHObject.h>
#include <ccPickingHub.h>
#include <ccPickingListener.h>
#include <ccPointCloud.h>
class CoordinateTransformationDlg;

class TransPlugin : public QObject
    , public ccStdPluginInterface
    , public ccPickingListener
{
	Q_OBJECT
	Q_INTERFACES(ccPluginInterface ccStdPluginInterface)
	Q_PLUGIN_METADATA(IID "cccorp.cloudcompare.plugin.TransPlugin" FILE "../info.json")

  public:
	explicit TransPlugin(QObject* parent = nullptr);
	~TransPlugin() override;

	void            onNewSelection(const ccHObject::Container& selectedEntities) override;
	QList<QAction*> getActions() override;
	void            onItemPicked(const PickedItem& picked) override;

  private slots:
	void startCoordinateTransformation();

  private:
	QAction*                     m_action;
	CoordinateTransformationDlg* m_dlg = nullptr;
	ccPointCloud* m_currentCloud = nullptr;
};