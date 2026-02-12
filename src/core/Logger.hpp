#pragma once

#include <spdlog/spdlog.h>
#include <spdlog/sinks/stdout_color_sinks.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <memory>
#include <iostream>

namespace Core {
    namespace Logging {
        class Logger {
        public:
            static void init(const std::string& logFile = "terrain_visualizer.log") {
                try {
                    auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();
                    console_sink->set_level(spdlog::level::info);
                    console_sink->set_pattern("[%H:%M:%S] [%^%l%$] %v");

                    auto file_sink = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
                        logFile, 1024 * 1024 * 5, 3);
                    file_sink->set_level(spdlog::level::trace);
                    file_sink->set_pattern("[%Y-%m-%d %H:%M:%S.%e] [%l] [%t] %v");

                    std::vector<spdlog::sink_ptr> sinks{ console_sink, file_sink };
                    auto logger = std::make_shared<spdlog::logger>("multi_sink", sinks.begin(), sinks.end());
                    logger->set_level(spdlog::level::trace);

                    spdlog::set_default_logger(logger);
                    spdlog::flush_on(spdlog::level::warn);

                    spdlog::info("Logger initialized");
                }
                catch (const spdlog::spdlog_ex& ex) {
                    std::cerr << "Log initialization failed: " << ex.what() << std::endl;
                }
            }

            static void setLevel(spdlog::level::level_enum level) {
                spdlog::set_level(level);
            }
        };
    }
}