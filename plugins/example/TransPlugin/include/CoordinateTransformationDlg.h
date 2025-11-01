#pragma once
#include <FileIOFilter.h>
#include <QDialog>
#include <QTableWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMainWindow>  
#include <ccPointCloud.h>
#include <ccGLMatrix.h>
#include <Eigen/Dense>

class CoordinateTransformationDlg : public QDialog
{
    Q_OBJECT

public:
    explicit CoordinateTransformationDlg(ccPointCloud* cloud, QMainWindow* parent = nullptr);
    ~CoordinateTransformationDlg();

    void addPickedPoint(const CCVector3& P);

private slots:
    void onComputeTransformation();
    void onApplyTransformation();
    void onSaveAsLAS();
signals:
    void entityChanged(ccHObject* entity);
	    void dialogClosed();
private:
    void setupUI();
    bool validateInput();
    bool computeTransformationMatrix();
    void addPointToTable(const CCVector3& P);
    
    QTableWidget* m_tableWidget;
    ccPointCloud* m_cloud;
    
    std::vector<CCVector3> m_cloudPoints;
    std::vector<CCVector3> m_gpsPoints;
    ccGLMatrix m_transformation;
    bool m_transformationComputed = false;

    enum TableColumns {
        COL_INDEX,
        COL_X, COL_Y, COL_Z,
        COL_GPS_X, COL_GPS_Y, COL_GPS_Z,
        COL_ENABLED,
        COL_COUNT
    };
};