#include "GeoTiffReader.h"

using namespace Core::Data;

Core::Data::GeoTiffReader::GeoTiffReader()
{
    ensureGdalInitialized();
}

Core::Data::GeoTiffReader::GeoTiffReader(std::unique_ptr<IDataSource> source)
{
    ensureGdalInitialized();

    setSource(std::move(source));
}

void Core::Data::GeoTiffReader::setSource(std::unique_ptr<IDataSource> source)
{
    GDALDataset* raw = source->open();
    if (!raw)
    {
        spdlog::error("Failed to read source: {}", source->getSource());
        throw std::runtime_error("Failed to open dataset");
    }

    m_dataset.reset(raw);

    if (!read())
    {
        spdlog::error("Failed to read GeoTIFF file");
        throw std::runtime_error("Failed to read GeoTIFF");
    }
}

bool GeoTiffReader::read() 
{
    if (!m_dataset)
        return false;

    spdlog::info("Reading GeoTIFF");

    const int width = m_dataset->GetRasterXSize();
    const int height = m_dataset->GetRasterYSize();

    if (width <= 0 || height <= 0)
    {
        spdlog::error("Invalid raster dimensions");
        return false;
    }

    spdlog::debug("Image dimensions: {}x{}", width, height);
    spdlog::debug("Number of bands: {}", m_dataset->GetRasterCount());

    auto elevData = std::make_shared<ElevationData>(width, height);

    GDALRasterBand* band = m_dataset->GetRasterBand(1);
    if (!band) {
        spdlog::error("Failed to get raster band");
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

    if (!readMetadata()) {
        spdlog::warn("Failed to read metadata (non-critical)");
    }

    if (!readStatistics(band)) {
        spdlog::warn("Failed to read statistics (non-critical)");
    }

    if (!applyGeoBounds(elevData))
    {
        spdlog::warn("Failed to apply GeoBounds");
    }

    m_elevation = elevData;

    spdlog::info("Successfully loaded GeoTIFF ({}x{}, {:.2f} - {:.2f} m)",
        width, height,
        elevData->getMinElevation(),
        elevData->getMaxElevation());

    return true;
}

bool GeoTiffReader::readMetadata() {
    if (!m_dataset) return false;

    char** metadata = m_dataset->GetMetadata();
    std::vector<std::string> globalMetadata;

    if (metadata) {
        for (int i = 0; metadata[i] != nullptr; ++i) {
            globalMetadata.emplace_back(metadata[i]);
            spdlog::trace("Global metadata: {}", metadata[i]);
        }
    }

    m_metadata[Metadata::Global] = std::move(globalMetadata);

    double geoTransform[6];
    if (m_dataset->GetGeoTransform(geoTransform) == CE_None) {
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

    const char* projection = m_dataset->GetProjectionRef();
    if (projection && strlen(projection) > 0) {
        spdlog::debug("Projection: {}", projection);
    }

    GDALRasterBand* band = m_dataset->GetRasterBand(1);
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
        FALSE,
        TRUE,
        &min, &max, &mean, &stddev
    );

    if (err == CE_None) {
        m_elevationStats[ElevationStat::Min] = min;
        m_elevationStats[ElevationStat::Max] = max;
        m_elevationStats[ElevationStat::Mean] = mean;
        m_elevationStats[ElevationStat::StdDev] = stddev;

        spdlog::info("Elevation statistics: Min={:.2f}, Max={:.2f}, Mean={:.2f}, StdDev={:.2f}",
            min, max, mean, stddev);

        return true;
    }

    spdlog::warn("Failed to compute statistics: {}", CPLGetLastErrorMsg());
    return false;
}

inline void Core::Data::GeoTiffReader::ensureGdalInitialized()
{
    static std::once_flag flag;

    std::call_once(flag, []() { 
        GDALAllRegister(); 
    });
}

bool GeoTiffReader::applyGeoBounds(std::shared_ptr<ElevationData> elevData)
{
    if (!m_dataset)
        return false;

    double gt[6];
    if (m_dataset->GetGeoTransform(gt) != CE_None)
        return false;

    int width = m_dataset->GetRasterXSize();
    int height = m_dataset->GetRasterYSize();

    double minX = gt[0];
    double maxY = gt[3];

    double maxX = gt[0] + width * gt[1] + height * gt[2];
    double minY = gt[3] + width * gt[4] + height * gt[5];

    double realMinX = std::min(minX, maxX);
    double realMaxX = std::max(minX, maxX);
    double realMinY = std::min(minY, maxY);
    double realMaxY = std::max(minY, maxY);

    spdlog::info("GeoBounds: X[{:.6f}, {:.6f}] Y[{:.6f}, {:.6f}]",
        realMinX, realMaxX, realMinY, realMaxY);

    elevData->setBounds(realMinX, realMinY, realMaxX, realMaxY);

    return true;
}
