#include "TransPlugin.h"

#include "CoordinateTransformationDlg.h"

#include <QtGui>

TransPlugin::TransPlugin(QObject* parent)
    : QObject(parent)
    , ccStdPluginInterface(":/CC/plugin/TransPlugin/info.json")
    , m_action(nullptr)
    , m_dlg(nullptr)
{
}
TransPlugin::~TransPlugin()
{
	if (m_app)
	{
		ccPickingHub* pickingHub = m_app->pickingHub();
		if (pickingHub)
		{
			pickingHub->removeListener(this);
		}
	}
	if (m_dlg)
	{
		delete m_dlg;
	}
}

void TransPlugin::onNewSelection(const ccHObject::Container& selectedEntities)
{
	if (m_action == nullptr)
	{
		return;
	}

	bool hasPointCloud = false;
	for (ccHObject* obj : selectedEntities)
	{
		if (obj->isA(CC_TYPES::POINT_CLOUD))
		{
			hasPointCloud = true;
			break;
		}
	}

	m_action->setEnabled(hasPointCloud);
}

QList<QAction*> TransPlugin::getActions()
{
	if (!m_action)
	{
		m_action = new QAction(QStringLiteral("Coordinate Transformation"), this);
		m_action->setToolTip(QStringLiteral("Coordinate transformation using GPS control points"));

		connect(m_action, &QAction::triggered, this, &TransPlugin::startCoordinateTransformation);
	}

	return {m_action};
}

void TransPlugin::startCoordinateTransformation()
{
	if (!m_app)
	{
		return;
	}

	const ccHObject::Container& selectedEntities = m_app->getSelectedEntities();
	ccPointCloud*               cloud            = nullptr;

	for (ccHObject* obj : selectedEntities)
	{
		if (obj->isA(CC_TYPES::POINT_CLOUD))
		{
			cloud = static_cast<ccPointCloud*>(obj);
			break;
		}
	}

	if (!cloud)
	{
		m_app->dispToConsole(QStringLiteral("Please select a point cloud first!"), ccMainAppInterface::ERR_CONSOLE_MESSAGE);
		return;
	}

	m_currentCloud = cloud;

	if (m_dlg)
	{
		m_dlg->close();
		delete m_dlg;
	}

	m_dlg = new CoordinateTransformationDlg(cloud, m_app->getMainWindow());
	if (m_dlg)
	{

		connect(m_dlg, &CoordinateTransformationDlg::entityChanged, this, [this](ccHObject* entity)
		        {
            if (m_app && entity) {
                m_app->addToDB(entity, false, true, false);
                m_app->refreshAll();
                m_app->dispToConsole(QStringLiteral("Transformed point cloud added to DB tree: %1").arg(entity->getName()), 
                                    ccMainAppInterface::STD_CONSOLE_MESSAGE);
            } });

		connect(m_dlg, &CoordinateTransformationDlg::dialogClosed, this, [this]()
		        {
            if (m_app) {
                ccPickingHub* pickingHub = m_app->pickingHub();
                if (pickingHub) {
                    pickingHub->removeListener(this);
                }
            }
            m_currentCloud = nullptr; });

		m_dlg->show();
		m_dlg->raise();
		m_dlg->activateWindow();

		ccPickingHub* pickingHub = m_app->pickingHub();
		if (pickingHub)
		{
			pickingHub->removeListener(this);
			pickingHub->addListener(this, true);

			m_app->dispToConsole(QStringLiteral("Please click on the point cloud to select control points..."), ccMainAppInterface::STD_CONSOLE_MESSAGE);
			m_app->dispToConsole(QStringLiteral("Press ESC to exit picking mode"), ccMainAppInterface::STD_CONSOLE_MESSAGE);
		}
	}
}

void TransPlugin::onItemPicked(const PickedItem& picked)
{
	if (m_dlg && picked.entity)
	{
		if (picked.entity->isA(CC_TYPES::POINT_CLOUD))
		{
			ccPointCloud* cloud = static_cast<ccPointCloud*>(picked.entity);
			m_dlg->addPickedPoint(picked.P3D);
		}
	}
}