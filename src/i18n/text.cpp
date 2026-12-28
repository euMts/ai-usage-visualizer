#include "text.h"
#include <atomic>

namespace {
// The UI and network tasks both read and change the language.
std::atomic<Language> current{Language::English};

constexpr const char* texts[][2] = {
#define X(id, english, portuguese) {english, portuguese},
    TEXTS(X)
#undef X
};
}

Language language() {
    return current;
}

void setLanguage(Language value) {
    current = value;
}

const char* tr(Text text) {
    return texts[static_cast<int>(text)][language() == Language::Portuguese];
}
