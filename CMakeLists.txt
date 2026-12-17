cmake_minimum_required(VERSION 3.21)

project(MyTradingView VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Quick QuickControls2 Network WebSockets LinguistTools)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(MyTradingView
    src/main.cpp
    src/services/LanguageManager.h
    src/services/LanguageManager.cpp
    src/services/WatchlistModel.h
    src/services/WatchlistModel.cpp
    src/services/AlertManager.h
    src/services/AlertManager.cpp
    src/core/Candle.h
    src/core/SeriesKey.h
    src/core/SampleSeries.h
    src/core/SampleSeries.cpp
    src/data/IDataSource.h
    src/data/BinanceAdapter.h
    src/data/BinanceAdapter.cpp
    src/data/MarketDataHub.h
    src/data/MarketDataHub.cpp
    src/chart/ChartItem.h
    src/chart/ChartItem.cpp
    src/chart/ChartLink.h
    src/chart/ChartLink.cpp
    src/chart/IndicatorItem.h
    src/chart/IndicatorItem.cpp
    src/indicators/IndicatorEngine.h
    src/indicators/IndicatorEngine.cpp
)

target_include_directories(MyTradingView PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/chart
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
)

# 主题与指标配置为 QML 单例，需在加入模块前声明
set_source_files_properties(qml/theme/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
set_source_files_properties(qml/ChartSettings.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(MyTradingView
    URI MyTradingView
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/ChartSettings.qml
        qml/theme/Theme.qml
        qml/components/TvButton.qml
        qml/components/TitleBar.qml
        qml/components/WindowButton.qml
        qml/components/WindowResizeArea.qml
        qml/components/TopToolbar.qml
        qml/components/DrawingToolbar.qml
        qml/components/StatusBar.qml
        qml/components/SettingsPopup.qml
        qml/components/IndicatorDialog.qml
        qml/chart/ChartPane.qml
        qml/chart/IndicatorPane.qml
        qml/panels/SidePanel.qml
        qml/panels/WatchlistPanel.qml
        qml/panels/AlertPanel.qml
)

# 翻译：i18n/*.ts -> .qm -> 资源 :/i18n/<name>.qm
set(TS_FILES
    ${CMAKE_CURRENT_SOURCE_DIR}/i18n/app_en_US.ts
)

set(QM_FILES "")
foreach(ts_file IN LISTS TS_FILES)
    get_filename_component(qm_name ${ts_file} NAME_WE)
    set(qm_file ${CMAKE_CURRENT_BINARY_DIR}/i18n/${qm_name}.qm)
    add_custom_command(
        OUTPUT ${qm_file}
        COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_CURRENT_BINARY_DIR}/i18n
        COMMAND Qt6::lrelease ${ts_file} -qm ${qm_file}
        DEPENDS ${ts_file}
        COMMENT "lrelease ${qm_name}.ts"
        VERBATIM
    )
    list(APPEND QM_FILES ${qm_file})
endforeach()

set_source_files_properties(${QM_FILES} PROPERTIES GENERATED TRUE)

qt_add_resources(MyTradingView "translations"
    PREFIX "/i18n"
    BASE ${CMAKE_CURRENT_BINARY_DIR}/i18n
    FILES ${QM_FILES}
)

target_link_libraries(MyTradingView PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
    Qt6::WebSockets
)

# 开发期保留控制台以便查看 QML 日志，发布打包时再改为 TRUE
set_target_properties(MyTradingView PROPERTIES
    WIN32_EXECUTABLE FALSE
    MACOSX_BUNDLE FALSE
)
