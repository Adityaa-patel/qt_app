cmake_minimum_required(VERSION 3.24)
project(CS2Demoo VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 COMPONENTS
    Core
    Gui
    Widgets
    Network
    Concurrent
    Sql
    REQUIRED
)

# Core sources
set(PROJECT_SOURCES
    src/main.cpp
    src/mainwindow.h
    src/mainwindow.cpp
    src/models/framedata.h
    src/models/framedata.cpp
    src/models/replaymanager.h
    src/models/replaymanager.cpp
    src/models/DatabaseManager.h
    src/models/DatabaseManager.cpp
    src/models/AnalyticsWorker.h
    src/models/AnalyticsWorker.cpp
)

# Include only working UI components
set(UI_SOURCES
    src/ui/CS2Types.h
    src/ui/MapGraphicsView.h
    src/ui/MapGraphicsView.cpp
    src/ui/PlayerGraphicsItem.h
    src/ui/PlayerGraphicsItem.cpp
    src/ui/PlaybackTimelineWidget.h
    src/ui/PlaybackTimelineWidget.cpp
    src/ui/CustomRangeSlider.h
    src/ui/CustomRangeSlider.cpp
    src/ui/WaveformOverlayWidget.h
    src/ui/WaveformOverlayWidget.cpp
    src/ui/VolumeMeterWidget.h
    src/ui/VolumeMeterWidget.cpp
    src/ui/PlayerInfoWidget.h
    src/ui/PlayerInfoWidget.cpp
    src/ui/TimelineWidget.h
    src/ui/TimelineWidget.cpp
    src/ui/AnalyseManager.h
    src/ui/AnalyseManager.cpp
    src/ui/MatchesFilterWidget.h
    src/ui/MatchesFilterWidget.cpp
    src/ui/HeatmapGraphicsItem.h
    src/ui/HeatmapGraphicsItem.cpp
    src/ui/MatchStatsWidget.cpp
    src/ui/TimelineEventsWidget.h
    src/ui/TimelineEventsWidget.cpp
    # ── 2D Flashbang & Smoke Occlusion system ──────────────────────────────────
    src/ui/VisibilityPolygon.h
    src/ui/VisibilityPolygon.cpp
    src/ui/OcclusionRenderer.h
    src/ui/OcclusionRenderer.cpp
    src/ui/OverlaySettings.h
    src/ui/OverlaySettings.cpp
)

list(APPEND PROJECT_SOURCES ${UI_SOURCES})

add_executable(${PROJECT_NAME}
    ${PROJECT_SOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
    ${CMAKE_CURRENT_SOURCE_DIR}/src/models
)

# Pass the project root directory as a compile definition so source code
# can resolve data paths relative to the project rather than using hardcoded paths.
target_compile_definitions(${PROJECT_NAME} PRIVATE
    PROJECT_ROOT_DIR="${CMAKE_SOURCE_DIR}"
)

target_link_libraries(${PROJECT_NAME}
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Network
    Qt6::Concurrent
    Qt6::Sql
)


