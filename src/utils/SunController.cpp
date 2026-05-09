#include "SunController.h"
#include <algorithm>

using namespace Core::Utils;

SunController::SunController(QObject* parent)
    : QObject(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(60000);

    connect(m_timer, &QTimer::timeout, this, &SunController::recalculate);
}

void SunController::setMode(Mode mode)
{
    m_mode = mode;

    switch (mode) {
    case Mode::Fixed:
        m_timer->stop();
        m_azimuth = m_fixedAzimuth;
        m_altitude = m_fixedAltitude;
        emit sunChanged(m_azimuth, m_altitude);
        break;

    case Mode::Manual:
        m_timer->stop();
        recalculate();
        break;

    case Mode::System:
        recalculate();
        m_timer->start();
        break;
    }
}

void SunController::setManualTime(QTime time)
{
    m_manualTime = time;
    if (m_mode == Mode::Manual)
        recalculate();
}

void SunController::setLatitude(double lat)
{
    m_latitude = std::clamp(lat, -90.0, 90.0);
    if (m_mode != Mode::Fixed)
        recalculate();
}

void SunController::setFixedAzimuth(float azimuth)
{
    m_fixedAzimuth = std::fmod(azimuth, 360.0f);
    if (m_fixedAzimuth < 0.0f)
        m_fixedAzimuth += 360.0f;

    if (m_mode == Mode::Fixed) {
        m_azimuth = m_fixedAzimuth;
        emit sunChanged(m_azimuth, m_altitude);
    }
}

void SunController::setFixedAltitude(float altitude)
{
    m_fixedAltitude = std::clamp(altitude, 03.0f, 90.0f);

    if (m_mode == Mode::Fixed) {
        m_altitude = m_fixedAltitude;
        emit sunChanged(m_azimuth, m_altitude);
    }
}

void SunController::recalculate()
{
    QTime time;

    switch (m_mode) {
    case Mode::Fixed:
        return;
    case Mode::Manual:
        time = m_manualTime;
        break;
    case Mode::System:
        time = QTime::currentTime();
        break;
    }

    auto [az, alt] = timeToSunPos(time, m_latitude);
    m_azimuth = az;
    m_altitude = alt;

    emit sunChanged(m_azimuth, m_altitude);
}

std::pair<float, float> SunController::timeToSunPos(QTime time, double latitude)
{
    double hour = time.hour() + time.minute() / 60.0 + time.second() / 3600.0;

    double hourAngle = (hour - 12.0) * 15.0; 

    double latRad = qDegreesToRadians(latitude);
    double haRad = qDegreesToRadians(hourAngle);
    double declRad = 0.0;

    double sinAlt = std::sin(latRad) * std::sin(declRad)
        + std::cos(latRad) * std::cos(declRad) * std::cos(haRad);

    double altitudeRad = std::asin(std::clamp(sinAlt, -1.0, 1.0));
    double altitude = qRadiansToDegrees(altitudeRad);

    double cosAz = 0.0;
    double cosAlt = std::cos(altitudeRad);

    if (cosAlt > 1e-6) {
        cosAz = (std::sin(declRad) - std::sin(latRad) * sinAlt)
            / (std::cos(latRad) * cosAlt);
    }

    double azimuth = qRadiansToDegrees(std::acos(std::clamp(cosAz, -1.0, 1.0)));

    if (hour > 12.0)
        azimuth = 360.0 - azimuth;

    if (altitude < 0.0) {
        altitude = 0.0;
    }

    return {
        static_cast<float>(azimuth),
        static_cast<float>(altitude)
    };
}