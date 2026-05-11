#pragma once

#include <QObject>
#include <QTime>
#include <QTimer>
#include <cmath>
#include <QtMath>

namespace Core {
    namespace Utils {
        class SunController : public QObject
        {
            Q_OBJECT

        public:
            enum class Mode { Fixed, Manual, System };

            explicit SunController(QObject* parent = nullptr);

            void setMode(Mode mode);
            Mode getMode() const { return m_mode; }

            void setManualTime(QTime time);
            QTime getManualTime() const { return m_manualTime; }

            void setLatitude(double lat);
            double getLatitude() const { return m_latitude; }

            void setFixedAzimuth(float azimuth);
            void setFixedAltitude(float altitude);

            float getAzimuth() const { return m_azimuth; }
            float getAltitude() const { return m_altitude; }

        signals:
            void sunChanged(float azimuth, float altitude);

        private:
            Mode m_mode = Mode::Fixed;
            QTimer* m_timer = nullptr;

            float m_azimuth = 315.0f;
            float m_altitude = 45.0f;

            float m_fixedAzimuth = 315.0f;
            float m_fixedAltitude = 45.0f;

            double m_latitude = 53.9;
            QTime m_manualTime = QTime(12, 0);

            void recalculate();
            static std::pair<float, float> timeToSunPos(QTime time, double latitude);
        };
    }
}
