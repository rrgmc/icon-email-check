# Third-party libraries fetched at configure time, each pinned to a release.

include(FetchContent)

# Third-party code is built static, and its own tests are not built.
set(BUILD_SHARED_LIBS OFF)
set(BUILD_TESTING OFF)

# qtkeychain: passwords and tokens in the operating system's keychain.
set(BUILD_WITH_QT6 ON CACHE BOOL "" FORCE)
set(BUILD_TRANSLATIONS OFF CACHE BOOL "" FORCE)
set(BUILD_TEST_APPLICATION OFF CACHE BOOL "" FORCE)
FetchContent_Declare(qtkeychain
    URL https://github.com/frankosterfeld/qtkeychain/archive/refs/tags/0.15.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP ON)
FetchContent_MakeAvailable(qtkeychain)

# personal-ai-shared: only its update-check module (shared::update_check), which
# reads the update.json that each release attaches. Its contract is
# spec/update-check/ in that repository. To try a local checkout of it,
# configure with -DFETCHCONTENT_SOURCE_DIR_PERSONAL_AI_SHARED=<its folder>.
set(PAS_BUILD_UPDATE_CHECK ON)
FetchContent_Declare(personal_ai_shared
    GIT_REPOSITORY https://github.com/RangelReale/personal-ai-shared.git
    GIT_TAG v0.2.0
    GIT_SHALLOW TRUE
    SOURCE_SUBDIR cpp)
FetchContent_MakeAvailable(personal_ai_shared)
