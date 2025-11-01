/*
 * @Author: ZiYi Ma
 * @Date: 2025-10-15 22:26:41
 * @LastEditors:
 * @LastEditTime: 2025-10-15 22:32:55
 * @FilePath: /CloudCompare/qCC/hsslam/CCSimpleUI.h
 * @Description:
 *
 * Copyright (c) 2025 by ${402674230@qq.com}, All Rights Reserved.
 */
//
// Created by lenovo on 2025/9/29.
//

#ifndef CLOUDCOMPAREPROJECTS_CCSIMPLEUI_H
#define CLOUDCOMPAREPROJECTS_CCSIMPLEUI_H

#include <QMainWindow>

// Local
#include "ccEntityAction.h"
#include "ccMainAppInterface.h"
#include "ccPickingListener.h"

class QTreeWidget;
class QTextEdit;
class QDockWidget;

class CCSimpleUI : public QMainWindow
{
	Q_OBJECT

  public:
	//! Default constructor
	CCSimpleUI(ccMainAppInterface* appInterface = nullptr, QWidget* parent = nullptr);
	void addToDB(ccHObject* object, bool updateZoom = true, bool autoExpandDBTree = true, bool checkDimensions = true);
	void loadAndAddFiles(const QStringList& filenames);

	//! Default desctructor
	~CCSimpleUI() override;

  public:
	//! Returns the unique instance of this object
	//    static CCSimpleUI* TheInstance();

  private:
	QTreeWidget*        m_treeWidget;   // 侧边目录树
	QTextEdit*          m_logTextEdit;  // 日志输出区域
	ccMainAppInterface* m_appInterface; // CloudCompare接口实例

	void       setupUI();
	void       setupConnections();
	void       updateTreeWidget(ccHObject* object);
	ccHObject* getSelectedObject();
	ccHObject* loadFile(const QString& filename);

  private slots:
	void openPointCloud();
	void showSelectedCloud();
	void hideSelectedCloud();
	void onTreeSelectionChanged();
};

#endif // CLOUDCOMPAREPROJECTS_CCSIMPLEUI_H
