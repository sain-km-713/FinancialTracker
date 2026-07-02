cmake_minimum_required(VERSION 3.16)
project(FinancialTracker VERSION 1.0.0)

# ============================================
# 1. НАСТРОЙКА КОМПИЛЯТОРА И СТАНДАРТОВ
# ============================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ============================================
# 2. ПУТИ К QT
# ============================================
set(CMAKE_PREFIX_PATH "C:/Qt/6.8.3/msvc2022_64")
set(Qt6_DIR "C:/Qt/6.8.3/msvc2022_64/lib/cmake/Qt6")
list(APPEND CMAKE_MODULE_PATH "${CMAKE_PREFIX_PATH}/lib/cmake")

message(STATUS "========================================")
message(STATUS "ПУТИ К QT:")
message(STATUS "CMAKE_PREFIX_PATH: ${CMAKE_PREFIX_PATH}")
message(STATUS "Qt6_DIR: ${Qt6_DIR}")
message(STATUS "========================================")

# ============================================
# 3. ПОИСК QT
# ============================================
find_package(Qt6 REQUIRED COMPONENTS 
    Core 
    Widgets 
    Gui 
    Charts
)

if(Qt6_FOUND)
    message(STATUS "✅ Qt6 найден! Версия: ${Qt6_VERSION}")
    message(STATUS "✅ Qt6 Core: ${Qt6Core_FOUND}")
    message(STATUS "✅ Qt6 Widgets: ${Qt6Widgets_FOUND}")
    message(STATUS "✅ Qt6 Gui: ${Qt6Gui_FOUND}")
    message(STATUS "✅ Qt6 Charts: ${Qt6Charts_FOUND}")
else()
    message(FATAL_ERROR "❌ Qt6 НЕ НАЙДЕН! Проверь путь к Qt.")
endif()

# ============================================
# 4. ПОДКЛЮЧЕНИЕ JSON
# ============================================
set(JSON_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/libs/json/include")

if(EXISTS "${JSON_INCLUDE_DIR}/nlohmann/json.hpp")
    message(STATUS "✅ JSON найден: ${JSON_INCLUDE_DIR}")
else()
    message(WARNING "❌ JSON НЕ НАЙДЕН в ${JSON_INCLUDE_DIR}")
    message(WARNING "")
    message(WARNING "Пожалуйста, скачай JSON и распакуй в папку libs/json/include/")
    message(WARNING "")
    message(WARNING "Инструкция:")
    message(WARNING "1. Скачай: https://github.com/nlohmann/json/releases/download/v3.11.3/include.zip")
    message(WARNING "2. Распакуй в папку проекта")
    message(WARNING "3. Должно быть: FinancialTracker/libs/json/include/nlohmann/json.hpp")
    message(WARNING "")
    message(FATAL_ERROR "❌ Остановка сборки: JSON не найден!")
endif()

# ============================================
# 5. ИСХОДНЫЕ ФАЙЛЫ
# ============================================
set(SOURCES
    src/main.cpp
    src/AuthWindow.cpp
    src/MainWindow.cpp
    src/UserManager.cpp
    src/utils/CryptoUtils.cpp
)

set(HEADERS
    src/AuthWindow.h
    src/MainWindow.h
    src/UserManager.h
    src/models/User.h
    src/models/FinancialGoal.h
    src/utils/CryptoUtils.h
)

# Проверяем, что все файлы существуют
foreach(SOURCE_FILE ${SOURCES})
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${SOURCE_FILE}")
        message(WARNING "⚠️ Файл не найден: ${SOURCE_FILE}")
    endif()
endforeach()

foreach(HEADER_FILE ${HEADERS})
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${HEADER_FILE}")
        message(WARNING "⚠️ Файл не найден: ${HEADER_FILE}")
    endif()
endforeach()

# ============================================
# 6. ИСПОЛНЯЕМЫЙ ФАЙЛ
# ============================================
add_executable(${PROJECT_NAME} WIN32 ${SOURCES} ${HEADERS})

# ============================================
# 7. ПОДКЛЮЧЕНИЕ БИБЛИОТЕК
# ============================================
target_link_libraries(${PROJECT_NAME}
    Qt6::Core
    Qt6::Widgets
    Qt6::Gui
    Qt6::Charts
)

# ============================================
# 8. ПУТИ ДЛЯ ЗАГОЛОВОЧНЫХ ФАЙЛОВ
# ============================================
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/src/models
    ${CMAKE_CURRENT_SOURCE_DIR}/src/utils
    ${JSON_INCLUDE_DIR}
)

# ============================================
# 9. РЕСУРСЫ (СТИЛИ)
# ============================================
# Копируем папку resources в папку сборки
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources")
    file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/resources 
        DESTINATION ${CMAKE_CURRENT_BINARY_DIR}
    )
    message(STATUS "✅ Ресурсы скопированы в: ${CMAKE_CURRENT_BINARY_DIR}/resources")
else()
    message(WARNING "⚠️ Папка resources не найдена!")
endif()

# ============================================
# 10. СОЗДАНИЕ ПАПКИ DATA
# ============================================
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/data)
message(STATUS "✅ Папка data создана: ${CMAKE_CURRENT_BINARY_DIR}/data")

# ============================================
# 11. КОПИРОВАНИЕ DLL (ДЛЯ ЗАПУСКА БЕЗ Qt)
# ============================================
if(WIN32)
    set(QT_BIN_DIR "${CMAKE_PREFIX_PATH}/bin")
    set(QT_PLUGINS_DIR "${CMAKE_PREFIX_PATH}/plugins")
    set(OUTPUT_DIR "$<TARGET_FILE_DIR:${PROJECT_NAME}>")
    
    # Определяем суффикс для Debug/Release
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        set(QT_DLL_SUFFIX "d")
    else()
        set(QT_DLL_SUFFIX "")
    endif()
    
    # Список DLL для копирования
    set(QT_DLLS
        Qt6Core${QT_DLL_SUFFIX}
        Qt6Widgets${QT_DLL_SUFFIX}
        Qt6Gui${QT_DLL_SUFFIX}
        Qt6Charts${QT_DLL_SUFFIX}
        Qt6Network${QT_DLL_SUFFIX}
        Qt6OpenGL${QT_DLL_SUFFIX}
        Qt6OpenGLWidgets${QT_DLL_SUFFIX}
        Qt6Concurrent${QT_DLL_SUFFIX}
    )
    
    # Копируем DLL
    foreach(DLL ${QT_DLLS})
        if(EXISTS "${QT_BIN_DIR}/${DLL}.dll")
            add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${QT_BIN_DIR}/${DLL}.dll"
                    "${OUTPUT_DIR}"
                COMMENT "Копирование ${DLL}.dll"
            )
        else()
            message(WARNING "⚠️ DLL не найдена: ${QT_BIN_DIR}/${DLL}.dll")
        endif()
    endforeach()
    
    # Копируем папку platforms (ОБЯЗАТЕЛЬНО!)
    if(EXISTS "${QT_PLUGINS_DIR}/platforms/qwindows${QT_DLL_SUFFIX}.dll")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "${OUTPUT_DIR}/platforms"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${QT_PLUGINS_DIR}/platforms/qwindows${QT_DLL_SUFFIX}.dll"
                "${OUTPUT_DIR}/platforms"
            COMMENT "Копирование плагина платформы..."
        )
    endif()
    
    # Копируем папку styles
    if(EXISTS "${QT_PLUGINS_DIR}/styles/qwindowsvistastyle${QT_DLL_SUFFIX}.dll")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "${OUTPUT_DIR}/styles"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${QT_PLUGINS_DIR}/styles/qwindowsvistastyle${QT_DLL_SUFFIX}.dll"
                "${OUTPUT_DIR}/styles"
            COMMENT "Копирование стилей..."
        )
    endif()
    
    # Копируем папку imageformats
    if(EXISTS "${QT_PLUGINS_DIR}/imageformats/qico${QT_DLL_SUFFIX}.dll")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "${OUTPUT_DIR}/imageformats"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${QT_PLUGINS_DIR}/imageformats/qico${QT_DLL_SUFFIX}.dll"
                "${QT_PLUGINS_DIR}/imageformats/qjpeg${QT_DLL_SUFFIX}.dll"
                "${QT_PLUGINS_DIR}/imageformats/qsvg${QT_DLL_SUFFIX}.dll"
                "${OUTPUT_DIR}/imageformats"
            COMMENT "Копирование форматов изображений..."
        )
    endif()
    
    # Копируем папку iconengines
    if(EXISTS "${QT_PLUGINS_DIR}/iconengines/qsvgicon${QT_DLL_SUFFIX}.dll")
        add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E make_directory
                "${OUTPUT_DIR}/iconengines"
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${QT_PLUGINS_DIR}/iconengines/qsvgicon${QT_DLL_SUFFIX}.dll"
                "${OUTPUT_DIR}/iconengines"
            COMMENT "Копирование иконок..."
        )
    endif()
endif()

# ============================================
# 12. ФИНАЛЬНОЕ СООБЩЕНИЕ
# ============================================
message(STATUS "========================================")
message(STATUS "✅ КОНФИГУРАЦИЯ УСПЕШНО ЗАВЕРШЕНА!")
message(STATUS "========================================")
message(STATUS "📁 Путь к проекту: ${CMAKE_CURRENT_SOURCE_DIR}")
message(STATUS "📁 Папка сборки: ${CMAKE_CURRENT_BINARY_DIR}")
message(STATUS "📁 Исполняемый файл: ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.exe")
message(STATUS "========================================")