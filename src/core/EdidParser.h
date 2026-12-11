#pragma once

#include "core/Types.h"
#include <QByteArray>

namespace dscale {

class EdidParser {
public:
    static EdidInfo parse(const QByteArray &rawBytes);
    static EdidInfo parseHex(const QString &hexText);
};

} // namespace dscale
