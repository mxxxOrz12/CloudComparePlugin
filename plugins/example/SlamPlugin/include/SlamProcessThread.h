
#ifndef SLAM_PROCESSING_THREAD_HEADER
#define SLAM_PROCESSING_THREAD_HEADER

#include <QString>
#include <QThread>
#include <atomic>
#include <ccHObject.h>
class SlamProcessThread
    : public QThread
{
	Q_OBJECT

  public:
	SlamProcessThread(const QString& bagFile,
	                  const QString& configFile,
	                  const QString& outputPath,
	                  QObject*       parent = nullptr);
	~SlamProcessThread();

	void cancel();

  signals:
	void progressUpdated(int percent, const QString& message);
	void finished(bool success, const QString& resultMessage);
	void resultsReady(ccHObject* pointCloud, ccHObject* trajectory);

  protected:
	virtual void run() override;

  private:
	bool readConfigFile();
	bool processSlam();
	bool loadResultsToCloudCompare();

	QString           m_bagFile;
	QString           m_configFile;
	QString           m_outputPath;
	std::atomic<bool> m_cancelled;
};

#endif