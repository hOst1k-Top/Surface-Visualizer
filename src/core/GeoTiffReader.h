#pragma once

#include <memory>
#include <map>
#include <unordered_map>
#include <vector>
#include <string>
#include <filesystem>
#include "ElevationData.h"
#include <gdal_priv.h>
#include <spdlog/spdlog.h>
#include <stdexcept>

namespace Enums
{
    enum class Metadata
    {
        Global,
        RasterBand
    };

    enum class GeoTransform
    {
        UpperLeftX,
        UpperLeftY,
        PixelWidth,
        PixelHeight,
        RowRotation,
        ColRotation
    };

    enum class ElevationStat
    {
        Min,
        Max,
        Mean,
        StdDev
    };

}

namespace Core {
    namespace Data {
        using namespace Enums;

        class GeoTiffReader {
        public:
            explicit GeoTiffReader(const std::string& filePath);
            explicit GeoTiffReader(const std::filesystem::path& filePath);
            
            std::shared_ptr<ElevationData> getElevationData() const { return m_elevation; }

            double getElevationStat(ElevationStat stat) const {
                auto it = m_elevation_stats.find(stat);
                return it != m_elevation_stats.end() ? it->second : 0.0;
            }

            double getGeoTransform(GeoTransform param) const {
                auto it = m_geoTransform.find(param);
                return it != m_geoTransform.end() ? it->second : 0.0;
            }

            const std::vector<std::string>& getMetadata(Metadata type) const {
                static const std::vector<std::string> empty;
                auto it = m_metadata.find(type);
                return it != m_metadata.end() ? it->second : empty;
            }

            const std::string& getFilePath() const { return m_filePath; }

            
        private:
            bool read();
            bool readMetadata(GDALDataset* dataset);
            bool readStatistics(GDALRasterBand* band);

            std::string m_filePath;
            std::shared_ptr<ElevationData> m_elevation;
            std::map<ElevationStat, double> m_elevation_stats;
            std::map<Metadata, std::vector<std::string>> m_metadata;
            std::map<GeoTransform, double> m_geoTransform;
        };
    }
}