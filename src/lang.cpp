#include "lang.h"
#include "logger.h"

#include <coreinit/mcp.h>
#include <coreinit/userconfig.h>

#include <optional>

static Language sLanguage = Language::English;

static constexpr TranslatedStrings de_DE = {
#include "de_DE.lang"
};
static constexpr TranslatedStrings es_PE = {
#include "es_PE.lang"
};
static constexpr TranslatedStrings es_ES = {
#include "es_ES.lang"
};
static constexpr TranslatedStrings en_GB = {
#include "en_GB.lang"
};
static constexpr TranslatedStrings zh_CN = {
#include "zh_CN.lang"
};

// https://github.com/PretendoNetwork/Inkay/blob/68afedb5ee07832cd0b57be7f2ea3fd092f80233/common/sysconfig.cpp#L28
Language getSystemLanguage() {
    static std::optional<Language> cachedLanguage{};
    if (cachedLanguage)
        return *cachedLanguage;

    UCHandle handle = UCOpen();
    if (handle < 0) {
        DEBUG_FUNCTION_LINE_ERR("打开 UC 失败: %d", handle);
        return Language::English;
    }

    Language language;

    alignas(0x40) UCSysConfig settings = {
            .name = "cafe.language",
            .access = 0,
            .dataType = UC_DATATYPE_UNSIGNED_INT,
            .error = UC_ERROR_OK,
            .dataSize = sizeof(language),
            .data = &language,
    };

    UCError err = UCReadSysConfig(handle, 1, &settings);
    UCClose(handle);
    if (err != UC_ERROR_OK) {
        DEBUG_FUNCTION_LINE_ERR("读取 UC 失败: %d", err);
        return Language::English;
    }

    DEBUG_FUNCTION_LINE_VERBOSE("系统语言: %d", language);
    cachedLanguage = language;
    return language;
}

MCPRegion getSystemRegion() {
    static std::optional<MCPRegion> cachedRegion{};
    if (cachedRegion)
        return *cachedRegion;

    int32_t handle = MCP_Open();
    if (handle < 0) {
        DEBUG_FUNCTION_LINE_ERR("打开 MCP 失败: %d", handle);
        return MCPRegion::MCP_REGION_EUROPE;
    }

    alignas(0x40) MCPSysProdSettings settings{};
    MCPError err = MCP_GetSysProdSettings(handle, &settings);
    MCP_Close(handle);
    if (err != 0) {
        DEBUG_FUNCTION_LINE_ERR("GetSysProdSettings 失败: %d", err);
        return MCPRegion::MCP_REGION_EUROPE;
    }

    MCPRegion region = settings.product_area;
    cachedRegion = region;
    return region;
}

void setLanguage(Language newLanguage) {
    if (newLanguage == Language::System) {
        newLanguage = getSystemLanguage();
        MCPRegion region = getSystemRegion();
        switch (newLanguage) {
            case Language::Spanish:
                if (region != MCPRegion::MCP_REGION_USA) {
                    newLanguage = Language::SpanishSpain;
                }
                break;
            default:
                break;
        }
    }
    sLanguage = newLanguage;
}

const TranslatedStrings& getTranslatedStrings() {
    switch (sLanguage) {
        case Language::German:
            return de_DE;
        case Language::Spanish:
            return es_PE;
        case Language::SpanishSpain:
            return es_ES;
        case Language::ChineseSimplified:
        case Language::ChineseTraditional:
            return zh_CN;
        case Language::English:
        default:
            return en_GB;
    }
}
