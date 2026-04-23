#pragma once

#include <memory>
#include <map>
#include <unordered_map>
#include <vector>
#include <string>
#include <gdal_priv.h>
#include <spdlog/spdlog.h>
#include <stdexcept>
#include "ElevationData.h"
#include "IDataSource.hpp"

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
        using namespace Core::Datasource;

        class GeoTiffReader {
        public:
            GeoTiffReader();
            explicit GeoTiffReader(std::unique_ptr<IDataSource> source);

            ~GeoTiffReader() = default;

            GeoTiffReader(const GeoTiffReader&) = delete;
            GeoTiffReader& operator=(const GeoTiffReader&) = delete;

            GeoTiffReader(GeoTiffReader&&) noexcept = default;
            GeoTiffReader& operator=(GeoTiffReader&&) noexcept = default;

            std::shared_ptr<ElevationData> getElevationData() const { return m_elevation; }
            void setSource(std::unique_ptr<IDataSource> source);

            double getElevationStat(ElevationStat stat) const {
                auto it = m_elevationStats.find(stat);
                return it != m_elevationStats.end() ? it->second : 0.0;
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
            
        private:
            using GDALDatasetPtr = std::unique_ptr<GDALDataset, decltype(&GDALClose)>;
            static void ensureGdalInitialized();
            bool applyGeoBounds(std::shared_ptr<ElevationData> elevData);
            bool read();
            bool readMetadata();
            bool readStatistics(GDALRasterBand* band);

            GDALDatasetPtr m_dataset{ nullptr, GDALClose };

            std::shared_ptr<ElevationData> m_elevation;
            std::map<ElevationStat, double> m_elevationStats;
            std::map<Metadata, std::vector<std::string>> m_metadata;
            std::map<GeoTransform, double> m_geoTransform;
        };
    }
}