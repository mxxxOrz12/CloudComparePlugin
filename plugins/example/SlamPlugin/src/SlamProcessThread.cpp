#include "SlamProcessThread.h"

#include <FileIOFilter.h>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QTextStream>
#include <ccHObject.h>
#include <ccLog.h>
#include <ccPointCloud.h>
#include <ccPolyline.h>

SlamProcessThread::SlamProcessThread(const QString& bagFile,
                                     const QString& configFile,
                                     const QString& outputPath,
                                     QObject*       parent)
    : QThread(parent)
    , m_bagFile(bagFile)
    , m_configFile(configFile)
    , m_outputPath(outputPath)
    , m_cancelled(false)
{
}

SlamProcessThread::~SlamProcessThread()
{
	requestInterruption();
	wait();
}

void SlamProcessThread::run()
{
	emit progressUpdated(0, "Initializing...");

	if (!readConfigFile())
	{
		emit finished(false, "Failed to read config file");
		return;
	}

	if (m_cancelled)
	{
		emit finished(false, "Cancelled by user");
		return;
	}

	emit progressUpdated(30, "Processing SLAM...");

	if (!processSlam())
	{
		emit finished(false, "SLAM processing failed");
		return;
	}

	if (m_cancelled)
	{
		emit finished(false, "Cancelled by user");
		return;
	}

	emit progressUpdated(80, "Loading results...");

	if (!loadResultsToCloudCompare())
	{
		emit finished(false, "Failed to load results");
		return;
	}

	emit progressUpdated(100, "Completed");
	emit finished(true, "SLAM processing completed successfully");
}

bool SlamProcessThread::readConfigFile()
{
	QFileInfo configFileInfo(m_configFile);
	if (!configFileInfo.exists())
	{
		return false;
	}
	return true;
}

bool SlamProcessThread::processSlam()
{
	try
	{
		for (int i = 30; i < 80; i += 10)
		{
			if (m_cancelled)
				return false;
			QThread::msleep(1000);
			emit progressUpdated(i, QString("Processing... %1%").arg(i));
		}

		return true;
	}
	catch (const std::exception& e)
	{
		return false;
	}
}

bool SlamProcessThread::loadResultsToCloudCompare()
{
	QString                      lasFile  = "/home/ma/aircas/code/CloudCompare/plugins/example/SlamPlugin/data/result.las";
	QString                      trajFile = "/home/ma/aircas/code/CloudCompare/plugins/example/SlamPlugin/data/lidar_traj.txt";
	FileIOFilter::LoadParameters params;
	CC_FILE_ERROR                result;

	ccHObject* lasCloud = FileIOFilter::LoadFromFile(lasFile, params, result, QString());

	if (!lasCloud || result != CC_FERR_NO_ERROR)
	{
		return false;
	}

	QFile file(trajFile);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		delete lasCloud;
		return false;
	}

	ccPointCloud* trajPoints = new ccPointCloud("Trajectory Points");
	QTextStream   in(&file);
	int           trajCount = 0;

	while (!in.atEnd())
	{
		QString line = in.readLine();
		if (line.trimmed().isEmpty())
			continue;
		QStringList parts = line.split(QRegExp("\\s+"));
		if (parts.size() < 8)
			continue;

		bool  ok1, ok2, ok3;
		float tx = parts[5].toFloat(&ok1);
		float ty = parts[6].toFloat(&ok2);
		float tz = parts[7].toFloat(&ok3);
		if (ok1 && ok2 && ok3)
		{
			trajPoints->addPoint(CCVector3(tx, ty, tz));
			++trajCount;
		}
	}
	file.close();

	if (trajPoints->size() == 0)
	{
		delete trajPoints;
		delete lasCloud;
		return false;
	}

	ccPolyline* trajPolyline = new ccPolyline(trajPoints);
	trajPolyline->setName("Trajectory");
	trajPolyline->addPointIndex(0, trajPoints->size());
	trajPolyline->setWidth(2);

	trajPolyline->addChild(trajPoints);
	trajPoints->setEnabled(false);

	emit resultsReady(lasCloud, trajPolyline);
	return true;
}

void SlamProcessThread::cancel()
{
	m_cancelled = true;
}
