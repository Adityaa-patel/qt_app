#ifndef APPPATHS_H
#define APPPATHS_H

#include <QString>
#include <QDir>

// PROJECT_ROOT_DIR is injected by CMake at compile time via target_compile_definitions.
// It resolves to the absolute path of the CMake source directory on the machine that builds
// the project, so no hardcoded user paths are needed in source code.

#ifndef PROJECT_ROOT_DIR
#error "PROJECT_ROOT_DIR is not defined. Ensure CMakeLists.txt has: target_compile_definitions(... PRIVATE PROJECT_ROOT_DIR=\"${CMAKE_SOURCE_DIR}\")"
#endif

#define STRINGIFY_HELPER(x) #x
#define STRINGIFY(x) STRINGIFY_HELPER(x)

namespace AppPaths {

inline QString projectRoot() {
    return QStringLiteral(STRINGIFY(PROJECT_ROOT_DIR));
}

inline QString demosDir() {
    return QDir(projectRoot()).filePath("demos");
}

inline QString extractedDataDir() {
    return QDir(projectRoot()).filePath("extracted_match_data");
}

inline QString extractDemoScript() {
    return QDir(projectRoot()).filePath("extract_demo.py");
}

inline QString mapDir() {
    return QDir(projectRoot()).filePath("map");
}

inline QString dbPath() {
    return QDir(projectRoot()).filePath("tmp_folder/cs2_demoo.db");
}

inline QString buildDir() {
    return QDir(projectRoot()).filePath("build");
}

inline QString screenshotPath() {
    return QDir(buildDir()).filePath("screenshot.png");
}

} // namespace AppPaths

#endif // APPPATHS_H
