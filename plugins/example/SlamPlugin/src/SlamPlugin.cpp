

#include "SlamPlugin.h"

#include "ActionA.h"
#include "SlamConfigDialog.h"
#include "SlamProcessThread.h"

#include <QtGui>

SlamPlugin::SlamPlugin(QObject* parent)
    : QObject(parent)
    , ccStdPluginInterface(":/CC/plugin/SlamPlugin/info.json")
    , m_action(nullptr)
    , m_progressDialog(nullptr)
{
}

SlamPlugin::~SlamPlugin()
{
	if (m_processThread)
	{
		m_processThread->cancel();
		m_processThread->wait(1000);
		m_processThread->deleteLater();
	}

	if (m_progressDialog)
	{
		m_progressDialog->deleteLater();
	}
}

void SlamPlugin::onNewSelection(const ccHObject::Container& selectedEntities)
{
	if (m_action == nullptr)
	{
		return;
	}

	m_action->setEnabled(true);
}

QList<QAction*> SlamPlugin::getActions()
{
	if (!m_action)
	{

		m_action = new QAction("SLAM Processing", this);
		m_action->setIcon(QIcon(":/CC/plugin/SlamPlugin/images/icon.png"));
		m_action->setToolTip("Process SLAM from ROS bag file");
		connect(m_action, &QAction::triggered, this, &SlamPlugin::doAction);
	}

	return {m_action};
}

void SlamPlugin::doAction()
{
	m_app->dispToConsole("SLAM Processing action triggered!", ccMainAppInterface::STD_CONSOLE_MESSAGE);

	SlamConfigDialog configDialog;
	if (configDialog.exec() != QDialog::Accepted)
	{
		return;
	}

	QString bagFile    = configDialog.getBagFilePath();
	QString configFile = configDialog.getConfigFilePath();
	QString outputPath = configDialog.getOutputPath();

	if (bagFile.isEmpty() || !QFile::exists(bagFile))
	{
		m_app->dispToConsole("Error: Invalid bag file path", ccMainAppInterface::ERR_CONSOLE_MESSAGE);
		return;
	}

	m_progressDialog = new QProgressDialog("Processing SLAM...", "Cancel", 0, 100, nullptr);
	connect(m_progressDialog, &QProgressDialog::canceled, this, &SlamPlugin::onCancelled);
	m_progressDialog->setWindowModality(Qt::WindowModal);
	m_progressDialog->setMinimumDuration(0);
	m_progressDialog->setValue(0);
	m_progressDialog->show();

	m_processThread = new SlamProcessThread(bagFile, configFile, outputPath, this);
	connect(m_processThread, &SlamProcessThread::progressUpdated, m_progressDialog, &QProgressDialog::setValue);
	connect(m_processThread, &SlamProcessThread::finished, this, &SlamPlugin::onSlamFinished);
	connect(m_processThread, &SlamProcessThread::resultsReady, this, &SlamPlugin::onResultsReady);

	m_processThread->start();
	m_app->dispToConsole("SLAM processing started...", ccMainAppInterface::STD_CONSOLE_MESSAGE);
}

void SlamPlugin::onCancelled()
{
	if (m_processThread)
	{
		m_processThread->cancel();
	}
	if (m_progressDialog)
	{
		m_progressDialog->close();
		delete m_progressDialog;
		m_progressDialog = nullptr;
	}
	m_app->dispToConsole("SLAM processing cancelled by user.", ccMainAppInterface::STD_CONSOLE_MESSAGE);
}

void SlamPlugin::onSlamFinished(bool success, const QString& message)
{
	if (m_progressDialog)
	{
		m_progressDialog->close();
		delete m_progressDialog;
		m_progressDialog = nullptr;
	}
	if (success)
	{
		m_app->dispToConsole(QString("[SLAM] %1").arg(message), ccMainAppInterface::STD_CONSOLE_MESSAGE);
	}
	else
	{
		m_app->dispToConsole(QString("[SLAM] %1").arg(message), ccMainAppInterface::ERR_CONSOLE_MESSAGE);
	}
}

void SlamPlugin::onResultsReady(ccHObject* pointCloud, ccHObject* trajectory)
{
	if (pointCloud)
	{
		m_app->addToDB(pointCloud);
		m_app->dispToConsole("Added point cloud to database", ccMainAppInterface::STD_CONSOLE_MESSAGE);
	}

	if (trajectory)
	{
		m_app->addToDB(trajectory);
		m_app->dispToConsole("Added trajectory to database", ccMainAppInterface::STD_CONSOLE_MESSAGE);
	}
}