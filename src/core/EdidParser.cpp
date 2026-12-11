#include "core/EdidParser.h"

#include <QCryptographicHash>
#include <cstdint>

namespace dscale {

namespace {
QString extractEdidDescriptorText(const uint8_t *block) {
    // Bytes 5..17 (13 characters), terminated by 0x0A and padded with 0x20
    QString text;
    for (int i = 5; i < 18; ++i) {
        const uint8_t ch = block[i];
        if (ch == 0x0A || ch == 0x00) {
            break;
        }
        if (ch >= 0x20 && ch <= 0x7E) {
            text.append(QLatin1Char(static_cast<char>(ch)));
        }
    }
    return text.trimmed();
}
} // namespace

EdidInfo EdidParser::parse(const QByteArray &rawBytes) {
    EdidInfo info;
    if (rawBytes.isEmpty()) {
        return info;
    }

    info.rawSizeBytes = rawBytes.size();
    info.sha256Hash = QString::fromLatin1(
        QCryptographicHash::hash(rawBytes, QCryptographicHash::Sha256).toHex());

    if (rawBytes.size() < 128) {
        return info;
    }

    const auto *b = reinterpret_cast<const uint8_t *>(rawBytes.constData());
    static constexpr uint8_t kHeader[8] = {0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00};
    for (int i = 0; i < 8; ++i) {
        if (b[i] != kHeader[i]) {
            return info;
        }
    }

    info.present = true;

    // PNP 3-letter manufacturer ID (big-endian 16-bit at bytes 8..9)
    const uint16_t mfg = (static_cast<uint16_t>(b[8]) << 8) | static_cast<uint16_t>(b[9]);
    const char c1 = static_cast<char>(((mfg >> 10) & 0x1F) + 'A' - 1);
    const char c2 = static_cast<char>(((mfg >> 5) & 0x1F) + 'A' - 1);
    const char c3 = static_cast<char>((mfg & 0x1F) + 'A' - 1);
    if (c1 >= 'A' && c1 <= 'Z' && c2 >= 'A' && c2 <= 'Z' && c3 >= 'A' && c3 <= 'Z') {
        info.vendorId = QString::fromLatin1(&c1, 1) +
                        QString::fromLatin1(&c2, 1) +
                        QString::fromLatin1(&c3, 1);
    }

    // Little-endian product code (bytes 10..11) and numeric serial (bytes 12..15)
    info.productCode = static_cast<uint16_t>(b[10]) | (static_cast<uint16_t>(b[11]) << 8);
    info.numericSerial = static_cast<uint32_t>(b[12]) |
                         (static_cast<uint32_t>(b[13]) << 8) |
                         (static_cast<uint32_t>(b[14]) << 16) |
                         (static_cast<uint32_t>(b[15]) << 24);

    // 4 x 18-byte descriptor blocks starting at byte 54
    QString asciiFallbackName;
    for (int offset = 54; offset + 18 <= 126; offset += 18) {
        const uint8_t *desc = b + offset;
        // Monitor descriptor blocks start with 0x00 0x00 0x00 <tag> 0x00
        if (desc[0] == 0x00 && desc[1] == 0x00 && desc[2] == 0x00) {
            const uint8_t tag = desc[3];
            if (tag == 0xFC) {
                const QString name = extractEdidDescriptorText(desc);
                if (!name.isEmpty()) {
                    info.monitorName = name;
                }
            } else if (tag == 0xFE) {
                const QString text = extractEdidDescriptorText(desc);
                if (!text.isEmpty() && asciiFallbackName.isEmpty()) {
                    asciiFallbackName = text;
                }
            } else if (tag == 0xFF) {
                const QString ser = extractEdidDescriptorText(desc);
                if (!ser.isEmpty()) {
                    info.serialString = ser;
                }
            }
        }
    }

    if (info.monitorName.isEmpty() && !asciiFallbackName.isEmpty()) {
        info.monitorName = asciiFallbackName;
    }

    return info;
}

EdidInfo EdidParser::parseHex(const QString &hexText) {
    QString clean;
    clean.reserve(hexText.size());
    for (const QChar ch : hexText) {
        if (!ch.isSpace()) {
            clean.append(ch);
        }
    }
    return parse(QByteArray::fromHex(clean.toLatin1()));
}

} // namespace dscale
