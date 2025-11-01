#include "CCSimpleUI.h"

#include <GenericProgressCallback.h>
#include <QApplication>
#include <QDockWidget>
#include <QFileDialog>
#include <QMenuBar>
#include <QTextEdit>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <ccHObject.h>
#include <ccPointCloud.h>

CCSimpleUI::CCSimpleUI(ccMainAppInterface* appInterface, QWidget* parent)
    : QMainWindow(parent)
    , m_appInterface(appInterface)
{
	setupUI();
	setupConnections();
}

CCSimpleUI::~CCSimpleUI()
{
}

void CCSimpleUI::setupUI()
{
	// 设置主窗口
	resize(800, 600);

	// 创建菜单栏
	QMenuBar* menuBar = new QMenuBar(this);
	setMenuBar(menuBar);

	QMenu* fileMenu = menuBar->addMenu(tr("文件"));
	fileMenu->addAction(tr("打开点云"), this, &CCSimpleUI::openPointCloud);

	QMenu* controlMenu = menuBar->addMenu(tr("控制"));
	controlMenu->addAction(tr("显示选中点云"), this, &CCSimpleUI::showSelectedCloud);
	controlMenu->addAction(tr("隐藏选中点云"), this, &CCSimpleUI::hideSelectedCloud);

	// 创建工具栏

	// 创建侧边目录树
	QDockWidget* treeDock = new QDockWidget(tr("点云目录"), this);
	m_treeWidget          = new QTreeWidget();
	m_treeWidget->setHeaderLabel(tr("对象"));
	treeDock->setWidget(m_treeWidget);
	addDockWidget(Qt::LeftDockWidgetArea, treeDock);

	// 创建日志输出区域
	QDockWidget* logDock = new QDockWidget(tr("日志"), this);
	m_logTextEdit        = new QTextEdit();
	m_logTextEdit->setReadOnly(true);
	logDock->setWidget(m_logTextEdit);
	addDockWidget(Qt::BottomDockWidgetArea, logDock);

	// 中心区域留给CloudCompare的3D视图（由appInterface管理）
}

void CCSimpleUI::addToDB(ccHObject* object, bool updateZoom, bool autoExpandDBTree, bool checkDimensions)
{
	if (!m_appInterface)
	{
		m_logTextEdit->append(tr("错误: appInterface 未初始化"));
		return;
	}

	if (!object)
	{
		m_logTextEdit->append(tr("错误: 对象为空"));
		return;
	}

	m_appInterface->addToDB(object, updateZoom, autoExpandDBTree, checkDimensions);

	updateTreeWidget(object);

	m_logTextEdit->append(tr("已添加到数据库: %1").arg(object->getName()));
}

void CCSimpleUI::setupConnections()
{
	connect(m_treeWidget, &QTreeWidget::itemSelectionChanged, this, &CCSimpleUI::onTreeSelectionChanged);
}

void CCSimpleUI::openPointCloud()
{
	QString fileName = QFileDialog::getOpenFileName(this, tr("打开点云文件"), "", tr("LAS Files (*.las);;All Files (*)"));
	if (fileName.isEmpty())
		return;

	// 安全检查
	if (!m_appInterface)
	{
		m_logTextEdit->append(tr("错误: appInterface 未初始化"));
		return;
	}

	m_logTextEdit->append(tr("开始加载文件: %1").arg(fileName));

	try
	{
		CCCoreLib::GenericProgressCallback* progress  = nullptr;
		ccHObject*                          newObject = m_appInterface->loadFile(fileName.toStdString().c_str(), progress);

		if (newObject)
		{
			m_logTextEdit->append(tr("文件加载成功，对象名称: %1").arg(newObject->getName()));
			m_logTextEdit->append(tr("对象类型: %1").arg(newObject->getClassID()));

			// 添加到数据库
			m_appInterface->addToDB(newObject);
			m_logTextEdit->append(tr("已添加到数据库"));

			// 更新目录树
			updateTreeWidget(newObject);
			m_logTextEdit->append(tr("已更新目录树"));

			m_logTextEdit->append(tr("成功加载LAS文件: %1").arg(newObject->getName()));
		}
		else
		{
			m_logTextEdit->append(tr("加载LAS文件失败: %1").arg(fileName));
		}
	}
	catch (const std::exception& e)
	{
		m_logTextEdit->append(tr("异常错误: %1").arg(e.what()));
	}
	catch (...)
	{
		m_logTextEdit->append(tr("未知异常发生"));
	}
}

void CCSimpleUI::showSelectedCloud()
{
	ccHObject* selected = getSelectedObject();
	if (selected)
	{
		selected->setVisible(true);
		m_appInterface->refreshAll(); // 刷新视图
		m_logTextEdit->append(tr("显示点云: %1").arg(selected->getName()));
	}
	else
	{
		m_logTextEdit->append(tr("未选中任何点云"));
	}
}

void CCSimpleUI::hideSelectedCloud()
{
	ccHObject* selected = getSelectedObject();
	if (selected)
	{
		selected->setVisible(false);
		m_appInterface->refreshAll();
		m_logTextEdit->append(tr("隐藏点云: %1").arg(selected->getName()));
	}
	else
	{
		m_logTextEdit->append(tr("未选中任何点云"));
	}
}

void CCSimpleUI::onTreeSelectionChanged()
{
	ccHObject* selected = getSelectedObject();
	if (selected)
	{
		m_logTextEdit->append(tr("选中点云: %1").arg(selected->getName()));
	}
}

void CCSimpleUI::updateTreeWidget(ccHObject* object)
{
	if (!object || !m_treeWidget)
		return;

	QTreeWidgetItem* item = new QTreeWidgetItem(m_treeWidget);

	item->setCheckState(0, Qt::Checked);

	QString objectName = object->getName();
	if (objectName.isEmpty())
	{
		objectName = tr("未命名对象");
	}
	item->setText(0, objectName);

	QIcon   icon;
	QString typeText;

	if (object->isA(CC_TYPES::POINT_CLOUD))
	{
		// 点云图标
		icon     = QIcon(":/hsslam/images/icon/cloud.png");
		typeText = tr("点云");

		// 显示点数量
		ccPointCloud* cloud = static_cast<ccPointCloud*>(object);
		item->setText(2, tr("点数: %1").arg(cloud->size()));
	}
	else if (object->isA(CC_TYPES::POLY_LINE))
	{
		icon     = QIcon(":/hsslam/images/icon/traj.png");
		typeText = tr("轨迹");
	}

	item->setIcon(0, icon);
	item->setText(1, typeText);

	// 存储对象指针
	item->setData(0, Qt::UserRole, QVariant::fromValue(reinterpret_cast<quintptr>(object)));
}

ccHObject* CCSimpleUI::getSelectedObject()
{
	QList<QTreeWidgetItem*> selectedItems = m_treeWidget->selectedItems();
	if (!selectedItems.isEmpty())
	{
		//        return selectedItems[0]->data(0, Qt::UserRole).value<ccHObject*>();
	}
	return nullptr;
}

void CCSimpleUI::loadAndAddFiles(const QStringList& filenames)
{
	if (!m_appInterface)
	{
		m_logTextEdit->append(tr("错误: appInterface 未初始化"));
		return;
	}

	if (filenames.isEmpty())
	{
		m_logTextEdit->append(tr("警告: 文件列表为空"));
		return;
	}

	int successCount = 0;
	for (const QString& filename : filenames)
	{
		ccHObject* loadedObject = loadFile(filename);
		if (loadedObject)
		{
			addToDB(loadedObject);
			successCount++;
		}
	}

	m_logTextEdit->append(tr("成功加载 %1/%2 个文件").arg(successCount).arg(filenames.size()));
}

ccHObject* CCSimpleUI::loadFile(const QString& filename)
{
	if (!m_appInterface)
	{
		return nullptr;
	}

	// 使用 CloudCompare 的文件加载机制
	CCCoreLib::GenericProgressCallback* progress  = nullptr;
	ccHObject*                          newObject = m_appInterface->loadFile(filename.toStdString().c_str(), progress);

	if (newObject)
	{
		m_logTextEdit->append(tr("成功加载文件: %1").arg(filename));
	}
	else
	{
		m_logTextEdit->append(tr("加载文件失败: %1").arg(filename));
	}

	return newObject;
}