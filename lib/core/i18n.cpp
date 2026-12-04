#include "i18n.h"

#include "model.h"

static const char* const kDe[] = {
#define X(id, de, en, ko) de,
    I18N_STRINGS(X)
#undef X
};
static const char* const kEn[] = {
#define X(id, de, en, ko) en,
    I18N_STRINGS(X)
#undef X
};

static const char* const kKo[] = {
#define X(id, de, en, ko) ko,
    I18N_STRINGS(X)
#undef X
};

static uint8_t gLang = LANG_DE;

void i18nSetLang(uint8_t lang) { gLang = lang < LANG_COUNT ? lang : uint8_t(LANG_DE); }
uint8_t i18nLang() { return gLang; }
const char* T(StrId id) {
  if (id >= S_COUNT) return "";
  if (gLang == LANG_KO) return kKo[id];
  return gLang == LANG_EN ? kEn[id] : kDe[id];
}

const char* i18nCode() { return gLang == LANG_KO ? "ko" : gLang == LANG_EN ? "en" : "de"; }
