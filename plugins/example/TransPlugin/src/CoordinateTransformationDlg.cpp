#include "CoordinateTransformationDlg.h"

#include <QFileDialog>
#include <QHeaderView>
#include <QMessageBox>
#include <QTableWidget>
#include <ccPointCloud.h>

CoordinateTransformationDlg::CoordinateTransformationDlg(ccPointCloud* cloud, QMainWindow* parent)
    : QDialog(parent)
    , m_tableWidget(nullptr)
    , m_cloud(cloud)
    , m_transformationComputed(false)
{
	setupUI();
}

CoordinateTransformationDlg::~CoordinateTransformationDlg()
{
}

void CoordinateTransformationDlg::addPickedPoint(const CCVector3& P)
{
	addPointToTable(P);
}

void CoordinateTransformationDlg::addPointToTable(const CCVector3& P)
{
	int row = m_tableWidget->rowCount();
	m_tableWidget->insertRow(row);

	m_tableWidget->setItem(row, COL_INDEX, new QTableWidgetItem(QString::number(row + 1)));
	m_tableWidget->setItem(row, COL_X, new QTableWidgetItem(QString::number(P.x, 'f', 3)));
	m_tableWidget->setItem(row, COL_Y, new QTableWidgetItem(QString::number(P.y, 'f', 3)));
	m_tableWidget->setItem(row, COL_Z, new QTableWidgetItem(QString::number(P.z, 'f', 3)));

	for (int col = COL_GPS_X; col <= COL_GPS_Z; ++col)
	{
		QTableWidgetItem* item = new QTableWidgetItem("0.0");
		item->setFlags(item->flags() | Qt::ItemIsEditable);
		m_tableWidget->setItem(row, col, item);
	}

	QTableWidgetItem* enabledItem = new QTableWidgetItem();
	enabledItem->setCheckState(Qt::Checked);
	enabledItem->setFlags(Qt::ItemIsUserCheckable | Qt::ItemIsEnabled);
	m_tableWidget->setItem(row, COL_ENABLED, enabledItem);

	m_cloudPoints.push_back(P);
	m_gpsPoints.push_back(CCVector3(0, 0, 0));
}

void CoordinateTransformationDlg::setupUI()
{
	setWindowTitle("coordinate transformation");
	setMinimumSize(1000, 400);
	QVBoxLayout* mainLayout = new QVBoxLayout(this);

	m_tableWidget = new QTableWidget(this);
	m_tableWidget->setColumnCount(COL_COUNT);
	m_tableWidget->setHorizontalHeaderLabels(QStringList()
	                                         << "number" << "CloudX" << "CloudY" << "CloudZ"
	                                         << "GPS_X" << "GPS_Y" << "GPS_Z" << "Choose");
	m_tableWidget->horizontalHeader()->setStretchLastSection(true);

	QHBoxLayout* buttonLayout = new QHBoxLayout();
	QPushButton* computeBtn   = new QPushButton(QStringLiteral("Compute Transformation"), this);
	QPushButton* applyBtn     = new QPushButton(QStringLiteral("Apply Transformation"), this);
	QPushButton* saveBtn      = new QPushButton(QStringLiteral("Save as LAS"), this);

	buttonLayout->addWidget(computeBtn);
	buttonLayout->addWidget(applyBtn);
	buttonLayout->addWidget(saveBtn);

	mainLayout->addWidget(new QLabel(QStringLiteral("Click on point cloud to select points, then enter corresponding GPS coordinates in the table:")));
	mainLayout->addWidget(m_tableWidget);
	mainLayout->addLayout(buttonLayout);

	connect(computeBtn, &QPushButton::clicked, this, &CoordinateTransformationDlg::onComputeTransformation);
	connect(applyBtn, &QPushButton::clicked, this, &CoordinateTransformationDlg::onApplyTransformation);
	connect(saveBtn, &QPushButton::clicked, this, &CoordinateTransformationDlg::onSaveAsLAS);
}

void CoordinateTransformationDlg::onComputeTransformation()
{
	if (!validateInput())
	{
		QMessageBox::warning(this, QStringLiteral("Warning"), QStringLiteral("Please select at least 3 points and enter corresponding GPS coordinates!"));
		return;
	}

	if (computeTransformationMatrix())
	{
		QMessageBox::information(this, QStringLiteral("Success"), QStringLiteral("Transformation parameters calculated successfully!"));
		m_transformationComputed = true;
	}
	else
	{
		QMessageBox::warning(this, QStringLiteral("Error"), QStringLiteral("Failed to calculate transformation parameters, please check input data!"));
	}
}

void CoordinateTransformationDlg::onApplyTransformation()
{
	if (!m_transformationComputed)
	{
		QMessageBox::warning(this, "warn", "please compute transformation first!");
		return;
	}

	if (!m_cloud)
	{
		QMessageBox::warning(this, "wrong", "cloud is null!");
		return;
	}

	ccPointCloud* transformedCloud = new ccPointCloud();
	transformedCloud->setName(QString("%1_transformed").arg(m_cloud->getName()));

	transformedCloud->reserve(m_cloud->size());
	for (unsigned i = 0; i < m_cloud->size(); ++i)
	{
		CCVector3 originalPoint    = *m_cloud->getPoint(i);
		CCVector3 transformedPoint = m_transformation * originalPoint;

		transformedCloud->addPoint(transformedPoint);
	}

	if (m_cloud->hasColors())
	{
		transformedCloud->reserveTheRGBTable();
		for (unsigned i = 0; i < m_cloud->size(); ++i)
		{
			transformedCloud->addColor(m_cloud->getPointColor(i));
		}
		transformedCloud->showColors(true);
	}

	if (m_cloud->hasNormals())
	{
		transformedCloud->reserveTheNormsTable();
		for (unsigned i = 0; i < m_cloud->size(); ++i)
		{
			transformedCloud->addNorm(m_cloud->getPointNormal(i));
		}
		transformedCloud->showNormals(true);
	}

	for (unsigned i = 0; i < m_cloud->getNumberOfScalarFields(); ++i)
	{
		CCCoreLib::ScalarField* srcSF = m_cloud->getScalarField(i);
		if (srcSF)
		{
			int sfIdx = transformedCloud->addScalarField(srcSF->getName());
			if (sfIdx >= 0)
			{
				CCCoreLib::ScalarField* destSF = transformedCloud->getScalarField(sfIdx);
				destSF->reserve(transformedCloud->size());
				for (unsigned j = 0; j < m_cloud->size(); ++j)
				{
					destSF->setValue(j, srcSF->getValue(j));
				}
				destSF->computeMinAndMax();
			}
		}
	}

	transformedCloud->setVisible(true);
	transformedCloud->setEnabled(true);

	if (m_cloud->getParent())
	{
		m_cloud->getParent()->addChild(transformedCloud);
	}

	emit entityChanged(transformedCloud);
}

void CoordinateTransformationDlg::onSaveAsLAS()
{
	if (!m_transformationComputed)
	{
		QMessageBox::warning(this, "warning", "please compute transformation first!");
		return;
	}

	ccPointCloud* transformedCloud = nullptr;
	if (m_cloud->getParent())
	{
		for (unsigned i = 0; i < m_cloud->getParent()->getChildrenNumber(); ++i)
		{
			ccHObject* child = m_cloud->getParent()->getChild(i);
			if (child->isA(CC_TYPES::POINT_CLOUD) && child != m_cloud)
			{
				transformedCloud = static_cast<ccPointCloud*>(child);
				break;
			}
		}
	}

	if (!transformedCloud)
	{
		QMessageBox::warning(this, "wrong", "please apply transformation first!");
		return;
	}

	const FileIOFilter::FilterContainer& filters = FileIOFilter::GetFilters();

	QSharedPointer<FileIOFilter> lasFilter;
	for (const QSharedPointer<FileIOFilter>& filter : filters)
	{
		if (filter->getDefaultExtension().toLower() == "las")
		{
			lasFilter = filter;
			break;
		}
	}

	if (!lasFilter)
	{
		QMessageBox::warning(this, "wrong ", "can't find las filter!");
		return;
	}

	QStringList filterList = lasFilter->getFileFilters(true);
	QString     selectedFilter;
	QString     filename = QFileDialog::getSaveFileName(this,
                                                    "save as LAS file",
                                                    QString(),
                                                    filterList.join(";;"),
                                                    &selectedFilter);

	if (filename.isEmpty())
		return;

	if (!filename.endsWith(".las", Qt::CaseInsensitive))
		filename += ".las";

	FileIOFilter::SaveParameters params;
	CC_FILE_ERROR                result = lasFilter->saveToFile(transformedCloud, filename, params);

	if (result == CC_FERR_NO_ERROR)
	{
		QMessageBox::information(this, "success", "file saved successfully!");
	}
}

bool CoordinateTransformationDlg::validateInput()
{
	int enabledCount = 0;
	for (int i = 0; i < m_tableWidget->rowCount(); ++i)
	{
		QTableWidgetItem* enabledItem = m_tableWidget->item(i, COL_ENABLED);
		if (enabledItem && enabledItem->checkState() == Qt::Checked)
		{
			enabledCount++;

			for (int col = COL_GPS_X; col <= COL_GPS_Z; ++col)
			{
				QTableWidgetItem* gpsItem = m_tableWidget->item(i, col);
				if (!gpsItem || gpsItem->text().isEmpty())
				{
					return false;
				}
				bool ok;
				gpsItem->text().toDouble(&ok);
				if (!ok)
				{
					return false;
				}
			}
		}
	}

	return enabledCount >= 3;
}

bool CoordinateTransformationDlg::computeTransformationMatrix()
{
	std::vector<CCVector3> sourcePoints;
	std::vector<CCVector3> targetPoints;

	for (int i = 0; i < m_tableWidget->rowCount(); ++i)
	{
		QTableWidgetItem* enabledItem = m_tableWidget->item(i, COL_ENABLED);
		if (enabledItem && enabledItem->checkState() == Qt::Checked)
		{
			double x = m_tableWidget->item(i, COL_X)->text().toDouble();
			double y = m_tableWidget->item(i, COL_Y)->text().toDouble();
			double z = m_tableWidget->item(i, COL_Z)->text().toDouble();
			sourcePoints.push_back(CCVector3(x, y, z));

			double gpsX = m_tableWidget->item(i, COL_GPS_X)->text().toDouble();
			double gpsY = m_tableWidget->item(i, COL_GPS_Y)->text().toDouble();
			double gpsZ = m_tableWidget->item(i, COL_GPS_Z)->text().toDouble();
			targetPoints.push_back(CCVector3(gpsX, gpsY, gpsZ));
		}
	}

	if (sourcePoints.size() < 3)
	{
		QMessageBox::warning(this, "wrong", "at least 3 points are required!");
		return false;
	}

	double          scale                  = 1.0;
	Eigen::Matrix3d R                      = Eigen::Matrix3d::Identity();
	Eigen::Vector3d T                      = Eigen::Vector3d::Zero();
	float           transformationData[16] = {0};

	try
	{
		CCVector3 sourceCenter(0, 0, 0);
		CCVector3 targetCenter(0, 0, 0);

		for (size_t i = 0; i < sourcePoints.size(); ++i)
		{
			sourceCenter += sourcePoints[i];
			targetCenter += targetPoints[i];
		}

		sourceCenter /= static_cast<float>(sourcePoints.size());
		targetCenter /= static_cast<float>(targetPoints.size());

		Eigen::Matrix3d H = Eigen::Matrix3d::Zero();

		for (size_t i = 0; i < sourcePoints.size(); ++i)
		{
			CCVector3 sourceCentered = sourcePoints[i] - sourceCenter;
			CCVector3 targetCentered = targetPoints[i] - targetCenter;

			H(0, 0) += sourceCentered.x * targetCentered.x;
			H(0, 1) += sourceCentered.x * targetCentered.y;
			H(0, 2) += sourceCentered.x * targetCentered.z;
			H(1, 0) += sourceCentered.y * targetCentered.x;
			H(1, 1) += sourceCentered.y * targetCentered.y;
			H(1, 2) += sourceCentered.y * targetCentered.z;
			H(2, 0) += sourceCentered.z * targetCentered.x;
			H(2, 1) += sourceCentered.z * targetCentered.y;
			H(2, 2) += sourceCentered.z * targetCentered.z;
		}

		Eigen::JacobiSVD<Eigen::Matrix3d> svd(H, Eigen::ComputeFullU | Eigen::ComputeFullV);
		Eigen::Matrix3d                   U = svd.matrixU();
		Eigen::Matrix3d                   V = svd.matrixV();

		R = V * U.transpose();

		if (sourcePoints.size() > 3)
		{
			double sourceVar = 0.0;
			double targetVar = 0.0;

			for (size_t i = 0; i < sourcePoints.size(); ++i)
			{
				CCVector3 sourceCentered = sourcePoints[i] - sourceCenter;
				CCVector3 targetCentered = targetPoints[i] - targetCenter;

				sourceVar += sourceCentered.x * sourceCentered.x + sourceCentered.y * sourceCentered.y + sourceCentered.z * sourceCentered.z;

				Eigen::Vector3d rotatedSource(
				    R(0, 0) * sourceCentered.x + R(0, 1) * sourceCentered.y + R(0, 2) * sourceCentered.z,
				    R(1, 0) * sourceCentered.x + R(1, 1) * sourceCentered.y + R(1, 2) * sourceCentered.z,
				    R(2, 0) * sourceCentered.x + R(2, 1) * sourceCentered.y + R(2, 2) * sourceCentered.z);

				targetVar += rotatedSource.dot(Eigen::Vector3d(targetCentered.x, targetCentered.y, targetCentered.z));
			}

			if (sourceVar > 0)
			{
				scale = targetVar / sourceVar;
			}
		}

		Eigen::Vector3d sourceCenterEigen(sourceCenter.x, sourceCenter.y, sourceCenter.z);
		Eigen::Vector3d targetCenterEigen(targetCenter.x, targetCenter.y, targetCenter.z);
		T = targetCenterEigen - scale * (R * sourceCenterEigen);

		transformationData[0]  = static_cast<float>(scale * R(0, 0));
		transformationData[1]  = static_cast<float>(scale * R(0, 1));
		transformationData[2]  = static_cast<float>(scale * R(0, 2));
		transformationData[3]  = static_cast<float>(T(0));
		transformationData[4]  = static_cast<float>(scale * R(1, 0));
		transformationData[5]  = static_cast<float>(scale * R(1, 1));
		transformationData[6]  = static_cast<float>(scale * R(1, 2));
		transformationData[7]  = static_cast<float>(T(1));
		transformationData[8]  = static_cast<float>(scale * R(2, 0));
		transformationData[9]  = static_cast<float>(scale * R(2, 1));
		transformationData[10] = static_cast<float>(scale * R(2, 2));
		transformationData[11] = static_cast<float>(T(2));
		transformationData[12] = 0.0f;
		transformationData[13] = 0.0f;
		transformationData[14] = 0.0f;
		transformationData[15] = 1.0f;

		m_transformation = ccGLMatrix(transformationData);

		double maxError   = 0.0;
		double totalError = 0.0;

		for (size_t i = 0; i < sourcePoints.size(); ++i)
		{
			CCVector3 transformedPoint = m_transformation * sourcePoints[i];
			CCVector3 error            = transformedPoint - targetPoints[i];
			double    pointError       = error.norm();

			totalError += pointError;
			if (pointError > maxError)
			{
				maxError = pointError;
			}
		}

		double meanError = totalError / sourcePoints.size();

		QString accuracyInfo = QStringLiteral("Transformation parameters calculated successfully!\n"
		                                      "Control points count: %1\n"
		                                      "Mean error: %2 meters\n"
		                                      "Max error: %3 meters")
		                           .arg(sourcePoints.size())
		                           .arg(meanError, 0, 'f', 3)
		                           .arg(maxError, 0, 'f', 3);

		QMessageBox::information(this, QStringLiteral("Transformation Result"), accuracyInfo);

		QString matrixInfo = QStringLiteral("=== Coordinate Transformation Matrix ===\n\n");
		matrixInfo += QStringLiteral("Transformation Matrix:\n");

		const float* data = m_transformation.data();
		for (int i = 0; i < 4; ++i)
		{
			matrixInfo += QStringLiteral("[ %1, %2, %3, %4 ]\n")
			                  .arg(data[i * 4], 10, 'f', 6)
			                  .arg(data[i * 4 + 1], 10, 'f', 6)
			                  .arg(data[i * 4 + 2], 10, 'f', 6)
			                  .arg(data[i * 4 + 3], 10, 'f', 6);
		}

		matrixInfo += QStringLiteral("\n=== Transformation Parameters Details ===\n\n");
		matrixInfo += QStringLiteral("Rotation-Scaling Matrix R:\n");
		matrixInfo += QStringLiteral("    [%1, %2, %3]\n")
		                  .arg(scale * R(0, 0), 12, 'f', 6)
		                  .arg(scale * R(0, 1), 12, 'f', 6)
		                  .arg(scale * R(0, 2), 12, 'f', 6);
		matrixInfo += QStringLiteral("    [%1, %2, %3]\n")
		                  .arg(scale * R(1, 0), 12, 'f', 6)
		                  .arg(scale * R(1, 1), 12, 'f', 6)
		                  .arg(scale * R(1, 2), 12, 'f', 6);
		matrixInfo += QStringLiteral("    [%1, %2, %3]\n")
		                  .arg(scale * R(2, 0), 12, 'f', 6)
		                  .arg(scale * R(2, 1), 12, 'f', 6)
		                  .arg(scale * R(2, 2), 12, 'f', 6);

		matrixInfo += QStringLiteral("\nTranslation Vector T: [%1, %2, %3]\n")
		                  .arg(T(0), 12, 'f', 6)
		                  .arg(T(1), 12, 'f', 6)
		                  .arg(T(2), 12, 'f', 6);
		matrixInfo += QStringLiteral("Scale factor: %1\n").arg(scale, 0, 'f', 6);

		QMessageBox::information(this, QStringLiteral("Transformation Matrix Details"), matrixInfo);

		return true;
	}
	catch (const std::exception& e)
	{
		QMessageBox::warning(this, QStringLiteral("Error"), QStringLiteral("Error calculating transformation parameters: %1").arg(e.what()));
		return false;
	}
}