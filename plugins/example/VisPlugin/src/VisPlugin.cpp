
#include "VisPlugin.h"

#include "ActionA.h"

#include <QInputDialog>
#include <QString>
#include <QtGui>
#include <ccColorScalesManager.h>
#include <ccHObjectCaster.h>
#include <ccPointCloud.h>
#include <ccScalarField.h>
#include <cfloat>
#include <chrono>
#include <iostream>
#include <unordered_map>

struct PointCloudStats
{
	QString name;
	int     uniqueId;
	double  minZ, maxZ;
	double  minIntensity, maxIntensity;
};

inline bool operator==(const PointCloudStats& a, const PointCloudStats& b)
{
	return a.name == b.name
	       && a.uniqueId == b.uniqueId
	       && a.minZ == b.minZ
	       && a.maxZ == b.maxZ
	       && a.minIntensity == b.minIntensity
	       && a.maxIntensity == b.maxIntensity;
}

class GlobalDBManager
{
  public:
	static GlobalDBManager& getInstance()
	{
		static GlobalDBManager instance;
		return instance;
	}
	void applyStatsToClouds(ccHObject* dbRoot)
	{
		if (!dbRoot)
			return;

		const std::string scalarFieldName = "Elevation_Z";

		ccHObject::Container clouds;
		dbRoot->filterChildren(clouds, true, CC_TYPES::POINT_CLOUD);

		for (ccHObject* obj : clouds)
		{
			if (auto* pc = ccHObjectCaster::ToPointCloud(obj))
			{
				int oldsfIdx = pc->getScalarFieldIndexByName(scalarFieldName.c_str());
				if (oldsfIdx >= 0)
					pc->deleteScalarField(oldsfIdx);

				int sfIdx = pc->addScalarField(scalarFieldName.c_str());
				if (sfIdx < 0)
					continue;

				ccScalarField* sf = dynamic_cast<ccScalarField*>(pc->getScalarField(sfIdx));
				if (!sf || !sf->resizeSafe(pc->size()))
				{
					pc->deleteScalarField(sfIdx);
					continue;
				}

				for (unsigned k = 0; k < pc->size(); ++k)
				{
					const CCVector3* P = pc->getPoint(k);
					sf->setValue(k, static_cast<ScalarType>(P ? P->z : 0.0));
				}
				sf->computeMinAndMax();
			}
		}
	}

	bool updateStatsFromDB(ccHObject* dbRoot, const QString& intensityFieldName = "Intensity")
	{

		if (!dbRoot)
			return false;

		ccHObject::Container clouds;
		dbRoot->filterChildren(clouds, true, CC_TYPES::POINT_CLOUD);

		std::unordered_map<int, PointCloudStats> oldStatsMap;
		for (const auto& s : stats)
			oldStatsMap[s.uniqueId] = s;

		std::vector<PointCloudStats> newStats;
		newStats.reserve(clouds.size());

		bool changed = false;

		auto calcTrimmedMinMax = [](std::vector<double>& vals, double& minV, double& maxV)
		{
			if (vals.empty())
			{
				minV = maxV = 0.0;
				return;
			}

			if (vals.size() >= 20)
			{
				std::sort(vals.begin(), vals.end());
				size_t n = vals.size();
				minV     = vals[static_cast<size_t>(n * 0.02)];
				maxV     = vals[static_cast<size_t>(n * 0.98)];
			}
			else
			{
				auto range = std::minmax_element(vals.begin(), vals.end());
				minV       = *range.first;
				maxV       = *range.second;
			}
		};

		bool firstCloud = true;

		for (ccHObject* obj : clouds)
		{
			if (auto* pc = ccHObjectCaster::ToPointCloud(obj))
			{
				int uid = pc->getUniqueID();

				auto it = oldStatsMap.find(uid);
				if (it != oldStatsMap.end())
				{
					newStats.push_back(it->second);
					continue;
				}
				PointCloudStats s;
				s.name     = pc->getName();
				s.uniqueId = uid;

				std::vector<double> zVals;
				std::vector<double> iVals;
				zVals.reserve(pc->size());
				iVals.reserve(pc->size());

				int intensityIdx = -1;
				if (!intensityFieldName.isEmpty() && pc->hasScalarFields())
					intensityIdx = pc->getScalarFieldIndexByName(intensityFieldName.toStdString());

				const size_t MAX_SAMPLE = 10000;
				size_t       step       = std::max<size_t>(1, pc->size() / MAX_SAMPLE);

				for (unsigned k = 0; k < pc->size(); k += step)
				{
					const CCVector3* P = pc->getPoint(k);
					if (P)
						zVals.push_back(P->z);

					if (intensityIdx >= 0)
					{
						ScalarType val = pc->getScalarField(intensityIdx)->getValue(k);
						iVals.push_back(static_cast<double>(val));
					}
				}

				calcTrimmedMinMax(zVals, s.minZ, s.maxZ);
				calcTrimmedMinMax(iVals, s.minIntensity, s.maxIntensity);

				newStats.push_back(s);
				changed = true;
			}
		}

		if (!changed && newStats.size() == stats.size())
		{
			return false;
		}

		if (newStats.size() != stats.size())
			changed = true;

		for (const auto& s : newStats)
		{
			if (firstCloud)
			{
				globalMinZ = s.minZ;
				globalMaxZ = s.maxZ;
				globalMinI = s.minIntensity;
				globalMaxI = s.maxIntensity;
				firstCloud = false;
			}
			else
			{
				globalMinZ = std::min(globalMinZ, s.minZ);
				globalMaxZ = std::max(globalMaxZ, s.maxZ);
				globalMinI = std::min(globalMinI, s.minIntensity);
				globalMaxI = std::max(globalMaxI, s.maxIntensity);
			}
		}

		stats = std::move(newStats);

		return true;
	}

	std::vector<PointCloudStats> stats;
	double                       globalMinZ, globalMaxZ;
	double                       globalMinI, globalMaxI;
};

VisPlugin::VisPlugin(QObject* parent)
    : QObject(parent)
    , ccStdPluginInterface(":/CC/plugin/VisPlugin/info.json")
    , m_action(nullptr)
{
}

void VisPlugin::onNewSelection(const ccHObject::Container& selectedEntities)
{
	if (m_action == nullptr)
	{
		return;
	}

	m_action->setEnabled(!selectedEntities.empty());
}

QList<QAction*> VisPlugin::getActions()
{
	static QList<QAction*> actions;

	if (actions.isEmpty())
	{
		QAction* actionElevation = new QAction("Elevation", this);
		actionElevation->setToolTip("Elevation");
		actionElevation->setIcon(QIcon(":/CC/plugin/VisPlugin/images/elevation.png"));
		connect(actionElevation, &QAction::triggered, this, &VisPlugin::applyElevationColorMap);

		QAction* actionIntensity = new QAction("Intensity", this);
		actionIntensity->setToolTip("Intensity");
		actionIntensity->setIcon(QIcon(":/CC/plugin/VisPlugin/images/intensity.png"));
		connect(actionIntensity, &QAction::triggered, this, &VisPlugin::applyIntensityColorMap);

		QAction* actionRGB = new QAction("RGB", this);
		actionRGB->setToolTip("RGB");
		actionRGB->setIcon(QIcon(":/CC/plugin/VisPlugin/images/RGB.png"));
		connect(actionRGB, &QAction::triggered, this, &VisPlugin::applyRGBColorMap);

		QAction* actionFusion = new QAction("EI", this);
		actionFusion->setToolTip("EI");
		actionFusion->setIcon(QIcon(":/CC/plugin/VisPlugin/images/EleIntensity.png"));
		connect(actionFusion, &QAction::triggered, this, &VisPlugin::applyIntensityElevationFusion);

		actions << actionElevation << actionIntensity << actionRGB << actionFusion;
	}

	return actions;
}

void VisPlugin::applyElevationColorMap()
{
	if (!m_app)
		return;

	auto& mgr     = GlobalDBManager::getInstance();
	bool  changed = mgr.updateStatsFromDB(m_app->dbRootObject());

	if (changed)
	{
		mgr.applyStatsToClouds(m_app->dbRootObject());
	}

	double minZ = mgr.globalMinZ;
	double maxZ = mgr.globalMaxZ;

	ccHObject::Container clouds;
	auto*                dbRoot = m_app->dbRootObject();
	if (!dbRoot)
		return;

	dbRoot->filterChildren(clouds, true, CC_TYPES::POINT_CLOUD);

	for (ccHObject* obj : clouds)
	{
		if (auto* pc = ccHObjectCaster::ToPointCloud(obj))
		{
			int sfIdx = pc->getScalarFieldIndexByName("Elevation_Z");
			if (sfIdx < 0)
				continue;

			ccScalarField* ccSf = dynamic_cast<ccScalarField*>(pc->getScalarField(sfIdx));
			if (!ccSf)
				continue;

			ccSf->setSaturationStart(static_cast<ScalarType>(minZ));
			ccSf->setSaturationStop(static_cast<ScalarType>(maxZ));

			if (auto* colorMgr = ccColorScalesManager::GetUniqueInstance())
			{
				ccSf->setColorScale(colorMgr->getDefaultScale(ccColorScalesManager::BGYR));
			}

			pc->setCurrentDisplayedScalarField(sfIdx);
			pc->showSF(true);
			pc->prepareDisplayForRefresh();
		}
	}

	m_app->refreshAll();
}
void VisPlugin::applyIntensityColorMap()
{
	if (!m_app)
		return;

	QString selectedField = QStringLiteral("Intensity");
	auto&   mgr           = GlobalDBManager::getInstance();
	bool    changed       = mgr.updateStatsFromDB(m_app->dbRootObject(), "Intensity");

	if (changed)
	{
		mgr.applyStatsToClouds(m_app->dbRootObject());
	}

	double minI = mgr.globalMinI;
	double maxI = mgr.globalMaxI;

	ccHObject::Container clouds;
	auto*                dbRoot = m_app->dbRootObject();
	if (!dbRoot)
		return;

	dbRoot->filterChildren(clouds, true, CC_TYPES::POINT_CLOUD);

	for (ccHObject* obj : clouds)
	{
		if (auto* pc = ccHObjectCaster::ToPointCloud(obj))
		{
			int sfIdx = pc->getScalarFieldIndexByName(selectedField.toStdString());
			if (sfIdx < 0)
				continue;

			ccScalarField* ccSf = dynamic_cast<ccScalarField*>(pc->getScalarField(sfIdx));
			if (!ccSf)
				continue;

			ccSf->setSaturationStart(static_cast<ScalarType>(minI));
			ccSf->setSaturationStop(static_cast<ScalarType>(maxI));

			if (auto* colorMgr = ccColorScalesManager::GetUniqueInstance())
				ccSf->setColorScale(colorMgr->getDefaultScale(ccColorScalesManager::BWR));

			pc->setCurrentDisplayedScalarField(sfIdx);
			pc->showSF(true);
			pc->prepareDisplayForRefresh();
		}
	}

	m_app->refreshAll();
}

void VisPlugin::applyRGBColorMap()
{
	if (!m_app)
		return;

	auto* dbRoot = m_app->dbRootObject();
	if (!dbRoot)
		return;

	ccHObject::Container clouds;
	dbRoot->filterChildren(clouds, true, CC_TYPES::POINT_CLOUD);

	bool anyApplied = false;

	for (ccHObject* obj : clouds)
	{
		if (auto* pc = ccHObjectCaster::ToPointCloud(obj))
		{
			if (pc->hasColors())
			{
				pc->showColors(true);
				pc->showSF(false);
				pc->prepareDisplayForRefresh();
				anyApplied = true;
			}
		}
	}

	if (anyApplied)
		m_app->refreshAll();
}

void VisPlugin::applyIntensityElevationFusion()
{
	if (!m_app)
		return;

	auto* dbRoot = m_app->dbRootObject();
	if (!dbRoot)
		return;

	QString selectedField = QStringLiteral("Intensity");

	auto& mgr     = GlobalDBManager::getInstance();
	bool  changed = mgr.updateStatsFromDB(dbRoot, selectedField);
	if (changed)
		mgr.applyStatsToClouds(dbRoot);

	double minI = mgr.globalMinI;
	double maxI = mgr.globalMaxI;
	double minZ = mgr.globalMinZ;
	double maxZ = mgr.globalMaxZ;

	ccHObject::Container clouds;
	dbRoot->filterChildren(clouds, true, CC_TYPES::POINT_CLOUD);

	for (ccHObject* obj : clouds)
	{
		if (auto* pc = ccHObjectCaster::ToPointCloud(obj))
		{
			int sfIdx = pc->getScalarFieldIndexByName(selectedField.toStdString());
			if (sfIdx < 0)
				continue;

			auto* intensityField = pc->getScalarField(sfIdx);
			if (!intensityField)
				continue;

			if (!pc->hasColors() && !pc->resizeTheRGBTable())
				continue;

			auto hsv2rgb = [](double h, double s, double v) -> ccColor::Rgb
			{
				h = std::fmod(h, 360.0);
				if (h < 0)
					h += 360.0;

				double c = v * s;
				double x = c * (1 - std::fabs(std::fmod(h / 60.0, 2) - 1));
				double m = v - c;

				double r, g, b;
				if (h < 60)
				{
					r = c;
					g = x;
					b = 0;
				}
				else if (h < 120)
				{
					r = x;
					g = c;
					b = 0;
				}
				else if (h < 180)
				{
					r = 0;
					g = c;
					b = x;
				}
				else if (h < 240)
				{
					r = 0;
					g = x;
					b = c;
				}
				else if (h < 300)
				{
					r = x;
					g = 0;
					b = c;
				}
				else
				{
					r = c;
					g = 0;
					b = x;
				}

				ccColor::Rgb color;
				color.r = static_cast<ColorCompType>((r + m) * 255.0);
				color.g = static_cast<ColorCompType>((g + m) * 255.0);
				color.b = static_cast<ColorCompType>((b + m) * 255.0);
				return color;
			};

			for (unsigned k = 0; k < pc->size(); ++k)
			{
				const CCVector3* P = pc->getPoint(k);
				if (!P)
					continue;

				double I = static_cast<double>(intensityField->getValue(k));
				double Z = static_cast<double>(P->z);

				double normZ = (maxZ > minZ) ? (Z - minZ) / (maxZ - minZ) : 0.0;
				if (normZ < 0.0)
					normZ = 0.0;
				if (normZ > 1.0)
					normZ = 1.0;

				double normI = (maxI > minI) ? (I - minI) / (maxI - minI) : 0.0;
				if (normI < 0.0)
					normI = 0.0;
				if (normI > 1.0)
					normI = 1.0;

				double hue = (1.0 - normZ) * 240.0; // 高度控制色相
				double val = 0.5 + 0.5 * normI;     // 强度控制亮度
				double sat = 1.0;

				ccColor::Rgb color = hsv2rgb(hue, sat, val);
				pc->setPointColor(k, color);
			}

			pc->showColors(true);
			pc->showSF(false);
			pc->prepareDisplayForRefresh();
		}
	}

	m_app->refreshAll();
}
