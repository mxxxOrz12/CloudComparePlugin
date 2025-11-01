
#ifndef SLAM_CONFIG_DIALOG_HEADER
#define SLAM_CONFIG_DIALOG_HEADER

#include <QDialog>

class QLineEdit;
class QPushButton;
class QComboBox;

class SlamConfigDialog : public QDialog
{
	Q_OBJECT

  public:
	explicit SlamConfigDialog(QWidget* parent = nullptr);
	~SlamConfigDialog() = default;

	QString getBagFilePath() const;
	QString getConfigFilePath() const;
	QString getOutputPath() const;

  private slots:
	void browseBagFile();
	void browseConfigFile();
	void browseOutputPath();
	void onAccept();

  private:
	void loadSettings();
	void saveSettings();

	QLineEdit*   m_bagFileEdit;
	QLineEdit*   m_configFileEdit;
	QLineEdit*   m_outputPathEdit;
	QPushButton* m_okButton;
	QPushButton* m_cancelButton;
};

#endif