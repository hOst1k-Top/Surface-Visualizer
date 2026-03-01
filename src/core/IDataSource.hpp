#pragma once

#include <memory>
#include <string>
#include "gdal_priv.h"

namespace Core
{
    namespace Datasource {
        class IDataSource
        {
        public:
            virtual ~IDataSource() = default;
            virtual GDALDataset* open() = 0;
            virtual std::string getSource() = 0;
        };
    }
}