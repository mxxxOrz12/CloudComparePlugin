// SlamConfigDialog.cpp
#include "SlamConfigDialog.h"

#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

SlamConfigDialog::SlamConfigDialog(QWidget* parent)
    : QDialog(parent)
    , m_bagFileEdit(nullptr)
    , m_configFileEdit(nullptr)
    , m_outputPathEdit(nullptr)
    , m_okButton(nullptr)
    , m_cancelButton(nullptr)
{
	setWindowTitle("SLAM Processing Configuration");
	setMinimumWidth(600);

	QVBoxLayout* mainLayout = new QVBoxLayout(this);

	QGroupBox*   inputGroup  = new QGroupBox("Input Files", this);
	QFormLayout* inputLayout = new QFormLayout(inputGroup);

	QHBoxLayout* bagLayout = new QHBoxLayout();
	m_bagFileEdit          = new QLineEdit(this);
	m_bagFileEdit->setPlaceholderText("Select ROS bag file...");
	QPushButton* bagBrowseBtn = new QPushButton("Browse...", this);
	bagLayout->addWidget(m_bagFileEdit);
	bagLayout->addWidget(bagBrowseBtn);
	inputLayout->addRow("Bag File:", bagLayout);

	connect(bagBrowseBtn, &QPushButton::clicked, this, &SlamConfigDialog::browseBagFile);

	QHBoxLayout* configLayout = new QHBoxLayout();
	m_configFileEdit          = new QLineEdit(this);
	m_configFileEdit->setPlaceholderText("Select config file (YAML/JSON)...");
	QPushButton* configBrowseBtn = new QPushButton("Browse...", this);
	configLayout->addWidget(m_configFileEdit);
	configLayout->addWidget(configBrowseBtn);
	inputLayout->addRow("Config File:", configLayout);

	connect(configBrowseBtn, &QPushButton::clicked, this, &SlamConfigDialog::browseConfigFile);

	QHBoxLayout* outputLayout = new QHBoxLayout();
	m_outputPathEdit          = new QLineEdit(this);
	m_outputPathEdit->setPlaceholderText("Select output directory...");
	QPushButton* outputBrowseBtn = new QPushButton("Browse...", this);
	outputLayout->addWidget(m_outputPathEdit);
	outputLayout->addWidget(outputBrowseBtn);
	inputLayout->addRow("Output Path:", outputLayout);

	connect(outputBrowseBtn, &QPushButton::clicked, this, &SlamConfigDialog::browseOutputPath);

	// QGroupBox*   optionsGroup  = new QGroupBox("Processing Options", this);
	// QFormLayout* optionsLayout = new QFormLayout(optionsGroup);

	// QLabel* optionsNote = new QLabel("Additional options can be added here for SLAM processing parameters.", this);
	// optionsNote->setWordWrap(true);
	// optionsLayout->addRow(optionsNote);

	QHBoxLayout* buttonLayout = new QHBoxLayout();
	m_okButton                = new QPushButton("Start Processing", this);
	m_cancelButton            = new QPushButton("Cancel", this);

	m_okButton->setDefault(true);
	m_okButton->setMinimumWidth(120);
	m_cancelButton->setMinimumWidth(80);

	buttonLayout->addStretch();
	buttonLayout->addWidget(m_okButton);
	buttonLayout->addWidget(m_cancelButton);


	mainLayout->addWidget(inputGroup);
	// mainLayout->addWidget(optionsGroup);
	mainLayout->addStretch();
	mainLayout->addLayout(buttonLayout);


	connect(m_okButton, &QPushButton::clicked, this, &SlamConfigDialog::onAccept);
	connect(m_cancelButton, &QPushButton::clicked, this, &SlamConfigDialog::reject);


	loadSettings();
}


QString SlamConfigDialog::getBagFilePath() const
{
	return m_bagFileEdit->text().trimmed();
}

QString SlamConfigDialog::getConfigFilePath() const
{
	return m_configFileEdit->text().trimmed();
}

QString SlamConfigDialog::getOutputPath() const
{
	return m_outputPathEdit->text().trimmed();
}

void SlamConfigDialog::browseBagFile()
{
	QString filter   = "ROS Bag Files (*.bag);;All Files (*.*)";
	QString filePath = QFileDialog::getOpenFileName(
	    this,
	    "Select ROS Bag File",
	    m_bagFileEdit->text(),
	    filter);

	if (!filePath.isEmpty())
	{
		m_bagFileEdit->setText(QDir::toNativeSeparators(filePath));

		if (m_outputPathEdit->text().isEmpty())
		{
			QFileInfo bagFileInfo(filePath);
			QString   suggestedOutput = QDir::toNativeSeparators(
                bagFileInfo.absoluteDir().filePath(bagFileInfo.baseName() + "_slam_output"));
			m_outputPathEdit->setText(suggestedOutput);
		}

		saveSettings();
	}
}

void SlamConfigDialog::browseConfigFile()
{
	QString filter   = "Config Files (*.yaml *.yml *.json);;All Files (*.*)";
	QString filePath = QFileDialog::getOpenFileName(
	    this,
	    "Select Config File",
	    m_configFileEdit->text(),
	    filter);

	if (!filePath.isEmpty())
	{
		m_configFileEdit->setText(QDir::toNativeSeparators(filePath));
		saveSettings();
	}
}

void SlamConfigDialog::browseOutputPath()
{
	QString dirPath = QFileDialog::getExistingDirectory(
	    this,
	    "Select Output Directory",
	    m_outputPathEdit->text());

	if (!dirPath.isEmpty())
	{
		m_outputPathEdit->setText(QDir::toNativeSeparators(dirPath));
		saveSettings();
	}
}

void SlamConfigDialog::loadSettings()
{
	QSettings settings("SLAM", "CloudCompareSLAM");

	QString lastBagPath    = settings.value("LastBagPath").toString();
	QString lastConfigPath = settings.value("LastConfigPath").toString();
	QString lastOutputPath = settings.value("LastOutputPath").toString();

	if (!lastBagPath.isEmpty())
		m_bagFileEdit->setText(lastBagPath);
	if (!lastConfigPath.isEmpty())
		m_configFileEdit->setText(lastConfigPath);
	if (!lastOutputPath.isEmpty())
		m_outputPathEdit->setText(lastOutputPath);
}

void SlamConfigDialog::saveSettings()
{
	QSettings settings("SLAM", "CloudCompareSLAM");

	if (!m_bagFileEdit->text().isEmpty())
	{
		settings.setValue("LastBagPath", m_bagFileEdit->text());
	}
	if (!m_configFileEdit->text().isEmpty())
	{
		settings.setValue("LastConfigPath", m_configFileEdit->text());
	}
	if (!m_outputPathEdit->text().isEmpty())
	{
		settings.setValue("LastOutputPath", m_outputPathEdit->text());
	}
}

void SlamConfigDialog::onAccept()
{
	QString bagFile    = getBagFilePath();
	QString configFile = getConfigFilePath();
	QString outputPath = getOutputPath();

	if (bagFile.isEmpty())
	{
		QMessageBox::warning(this, "Validation Error", "Please select a ROS bag file.");
		return;
	}

	if (!QFile::exists(bagFile))
	{
		QMessageBox::warning(this, "Validation Error", "The selected bag file does not exist.");
		return;
	}

	if (configFile.isEmpty())
	{
		QMessageBox::warning(this, "Validation Error", "Please select a config file.");
		return;
	}

	if (!QFile::exists(configFile))
	{
		QMessageBox::warning(this, "Validation Error", "The selected config file does not exist.");
		return;
	}

	if (outputPath.isEmpty())
	{
		QMessageBox::warning(this, "Validation Error", "Please select an output directory.");
		return;
	}

	QDir outputDir(outputPath);
	if (!outputDir.exists())
	{
		if (!outputDir.mkpath("."))
		{
			QMessageBox::warning(this, "Error", "Cannot create output directory.");
			return;
		}
	}

	QFile testFile(outputPath + "/test_write.tmp");
	if (testFile.open(QIODevice::WriteOnly))
	{
		testFile.remove();
	}
	else
	{
		QMessageBox::warning(this, "Error", "Output directory is not writable.");
		return;
	}

	saveSettings();
	QDialog::accept();
}