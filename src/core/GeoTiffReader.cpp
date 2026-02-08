// GeoTiffReader.cpp
#include "GeoTiffReader.h"
#include "ElevationData.h"
#include <gdal_priv.h>
#include <spdlog/spdlog.h>
#include <stdexcept>
#include <filesystem>

using namespace Core::Data;
namespace fs = std::filesystem;

GeoTiffReader::GeoTiffReader(const std::string& filePath)
    : m_filePath(filePath)
{
    if (!fs::exists(filePath)) {
        spdlog::error("File not found: {}", filePath);
        throw std::invalid_argument("File not found: " + filePath);
    }

    if (!fs::is_regular_file(filePath)) {
        spdlog::error("Path is not a regular file: {}", filePath);
        throw std::invalid_argument("Path is not a regular file: " + filePath);
    }

    static bool gdalInitialized = false;
    if (!gdalInitialized) {
        GDALAllRegister();
        spdlog::info("GDAL initialized");
        gdalInitialized = true;
    }

    if (!read()) {
        spdlog::error("Failed to read GeoTIFF file: {}", filePath);
        throw std::runtime_error("Failed to read GeoTIFF file: " + filePath);
    }
}

GeoTiffReader::GeoTiffReader(const fs::path& filePath)
    : GeoTiffReader(filePath.string())
{
}

bool GeoTiffReader::read() {
    spdlog::info("Reading GeoTIFF: {}", m_filePath);

    GDALDataset* dataset = static_cast<GDALDataset*>(
        GDALOpen(m_filePath.c_str(), GA_ReadOnly)
    );

    if (!dataset) {
        spdlog::error("Failed to open GeoTIFF file: {}", m_filePath);
        return false;
    }

    int width = dataset->GetRasterXSize();
    int height = dataset->GetRasterYSize();

    spdlog::debug("Image dimensions: {}x{}", width, height);
    spdlog::debug("Number of bands: {}", dataset->GetRasterCount());

    auto elevData = std::make_shared<ElevationData>(width, height);

    GDALRasterBand* band = dataset->GetRasterBand(1);
    if (!band) {
        spdlog::error("Failed to get raster band");
        GDALClose(dataset);
        return false;
    }

    spdlog::debug("Band data type: {}", GDALGetDataTypeName(band->GetRasterDataType()));

    std::vector<float> buffer(static_cast<size_t>(width) * height);

    CPLErr err = band->RasterIO(
        GF_Read, 0, 0, width, height,
        buffer.data(), width, height,
        GDT_Float32, 0, 0
    );

    if (err != CE_None) {
        spdlog::error("Failed to read raster data: {}", CPLGetLastErrorMsg());
        GDALClose(dataset);
        return false;
    }

    size_t validPixels = 0;
    size_t noDataPixels = 0;

    double noDataValue = band->GetNoDataValue();
    bool hasNoData = (noDataValue != 0.0); 

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            float value = buffer[y * width + x];

            if (hasNoData && std::abs(value - static_cast<float>(noDataValue)) < 1e-6f) {
                noDataPixels++;
                elevData->setElevation(x, y, std::numeric_limits<float>::quiet_NaN());
            }
            else {
                elevData->setElevation(x, y, value);
                validPixels++;
            }
        }
    }

    spdlog::debug("Valid pixels: {}, NoData pixels: {}", validPixels, noDataPixels);

    if (!readMetadata(dataset)) {
        spdlog::warn("Failed to read metadata (non-critical)");
    }

    if (!readStatistics(band)) {
        spdlog::warn("Failed to read statistics (non-critical)");
    }

    GDALClose(dataset);

    m_elevation = elevData;

    spdlog::info("Successfully loaded GeoTIFF: {} ({}x{}, {:.2f} - {:.2f} m)",
        m_filePath, width, height,
        elevData->getMinElevation(),
        elevData->getMaxElevation());

    return true;
}

bool GeoTiffReader::readMetadata(GDALDataset* dataset) {
    if (!dataset) return false;

    // Глобальные метаданные
    char** metadata = dataset->GetMetadata();
    std::vector<std::string> globalMetadata;

    if (metadata) {
        for (int i = 0; metadata[i] != nullptr; ++i) {
            globalMetadata.emplace_back(metadata[i]);
            spdlog::trace("Global metadata: {}", metadata[i]);
        }
    }

    m_metadata[Metadata::Global] = std::move(globalMetadata);

    // Геотрансформация
    double geoTransform[6];
    if (dataset->GetGeoTransform(geoTransform) == CE_None) {
        m_geoTransform[GeoTransform::UpperLeftX] = geoTransform[0];
        m_geoTransform[GeoTransform::PixelWidth] = geoTransform[1];
        m_geoTransform[GeoTransform::RowRotation] = geoTransform[2];
        m_geoTransform[GeoTransform::UpperLeftY] = geoTransform[3];
        m_geoTransform[GeoTransform::ColRotation] = geoTransform[4];
        m_geoTransform[GeoTransform::PixelHeight] = geoTransform[5];

        spdlog::debug("GeoTransform origin: ({:.6f}, {:.6f})",
            geoTransform[0], geoTransform[3]);
        spdlog::debug("GeoTransform pixel size: ({:.6f}, {:.6f})",
            geoTransform[1], geoTransform[5]);

        if (geoTransform[2] != 0.0 || geoTransform[4] != 0.0) {
            spdlog::debug("GeoTransform rotation: ({:.6f}, {:.6f})",
                geoTransform[2], geoTransform[4]);
        }
    }
    else {
        spdlog::warn("Failed to read GeoTransform");
        return false;
    }

    // Проекция
    const char* projection = dataset->GetProjectionRef();
    if (projection && strlen(projection) > 0) {
        spdlog::debug("Projection: {}", projection);
    }

    // Метаданные band
    GDALRasterBand* band = dataset->GetRasterBand(1);
    if (band) {
        char** bandMetadata = band->GetMetadata();
        std::vector<std::string> rasterMetadata;

        if (bandMetadata) {
            for (int i = 0; bandMetadata[i] != nullptr; ++i) {
                rasterMetadata.emplace_back(bandMetadata[i]);
                spdlog::trace("Band metadata: {}", bandMetadata[i]);
            }
        }

        m_metadata[Metadata::RasterBand] = std::move(rasterMetadata);

        // NoData значение
        int hasNoData = 0;
        double noDataValue = band->GetNoDataValue(&hasNoData);
        if (hasNoData) {
            spdlog::debug("NoData value: {}", noDataValue);
        }
    }

    return true;
}

bool GeoTiffReader::readStatistics(GDALRasterBand* band) {
    if (!band) return false;

    double min, max, mean, stddev;

    CPLErr err = band->GetStatistics(
        FALSE,  // bApproxOK - не использовать приближенные значения
        TRUE,   // bForce - вычислить, если не закешировано
        &min, &max, &mean, &stddev
    );

    if (err == CE_None) {
        m_elevation_stats[ElevationStat::Min] = min;
        m_elevation_stats[ElevationStat::Max] = max;
        m_elevation_stats[ElevationStat::Mean] = mean;
        m_elevation_stats[ElevationStat::StdDev] = stddev;

        spdlog::info("Elevation statistics: Min={:.2f}, Max={:.2f}, Mean={:.2f}, StdDev={:.2f}",
            min, max, mean, stddev);

        return true;
    }

    spdlog::warn("Failed to compute statistics: {}", CPLGetLastErrorMsg());
    return false;
}