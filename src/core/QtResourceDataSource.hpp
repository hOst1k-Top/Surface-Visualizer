#pragma once

#include "IDataSource.hpp"
#include <QString>
#include <QFile>
#include <QTemporaryFile>
#include <QByteArray>
#include <spdlog/spdlog.h>

namespace Core
{
    namespace Datasource {

        class QtResourceDataSource : public IDataSource
        {
        public:
            explicit QtResourceDataSource(QString resourcePath)
                : m_resourcePath(std::move(resourcePath))
            {
            }

            ~QtResourceDataSource()
            {
                if (!m_tempFilePath.isEmpty()) {
                    QFile::remove(m_tempFilePath);
                }
            }

            GDALDataset* open() override
            {
                QFile file(m_resourcePath);
                if (!file.open(QIODevice::ReadOnly)) {
                    spdlog::error("Failed to open Qt resource: {}", m_resourcePath.toStdString());
                    return nullptr;
                }

                QByteArray data = file.readAll();

                QTemporaryFile tmpFile;
                tmpFile.setAutoRemove(false);
                if (!tmpFile.open()) {
                    spdlog::error("Failed to create temporary file for GDAL");
                    return nullptr;
                }

                tmpFile.write(data);
                tmpFile.flush();
                m_tempFilePath = tmpFile.fileName();
                tmpFile.close();

                GDALDataset* dataset = static_cast<GDALDataset*>(
                    GDALOpen(m_tempFilePath.toStdString().c_str(), GA_ReadOnly)
                );

                if (!dataset) {
                    spdlog::error("GDAL failed to open temporary file: {}", m_tempFilePath.toStdString());
                    QFile::remove(m_tempFilePath);
                    m_tempFilePath.clear();
                    return nullptr;
                }

                return dataset;
            }

            std::string getSource() override
            {
                return m_resourcePath.toStdString();
            }

        private:
            QString m_resourcePath;
            QString m_tempFilePath;
        };

    }
}