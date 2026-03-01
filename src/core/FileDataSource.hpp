#pragma once

#include "IDataSource.hpp"
#include <string>

namespace Core
{
    namespace Datasource {
        class FileDataSource : public IDataSource
        {
        public:
            explicit FileDataSource(std::string path)
                : m_path(std::move(path)) {
            }

            GDALDataset* open() override
            {
                return static_cast<GDALDataset*>(
                    GDALOpen(m_path.c_str(), GA_ReadOnly)
                    );
            }

            std::string getSource() override
            {
                return m_path;
            }

        private:
            std::string m_path;
        };
    }
}