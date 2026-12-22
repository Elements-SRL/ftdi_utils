#include "infolayout.h"

#include <utility>

namespace InfoLayout {

namespace {

constexpr size_t OffLayoutVersion = 4;
constexpr size_t OffPayloadLength = 6;
constexpr size_t OffPayloadKind = 8;
constexpr size_t OffProductVersion = 10;
constexpr size_t OffProductSubversion = 12;
constexpr size_t OffFwMajor = 14;
constexpr size_t OffFwMinor = 16;
constexpr size_t OffFwPatch = 18;
constexpr size_t OffProtocol = 20;
constexpr size_t OffSpecific = 22;

/*! Integers are composed byte by byte: the buffer is never cast to wider types (alignment, endianness).
 *  The callers check the size before reading. */
uint16_t get16(std::span<const uint8_t> in, size_t offset) {
    return static_cast<uint16_t>(in[offset] | (in[offset + 1] << 8));
}

uint32_t get32(std::span<const uint8_t> in, size_t offset) {
    uint32_t value = 0;
    for (size_t i = 0; i < 4; i++) {
        value |= static_cast<uint32_t>(in[offset + i]) << (8 * i);
    }
    return value;
}

size_t payloadSizeFor(PayloadKind kind) {
    return kind == PayloadKind::Ftdi ? FtdiPayloadSize : OpalKellyPayloadSize;
}

bool isPrintable(uint8_t c) {
    return c >= 0x20 && c <= 0x7E;
}

std::string hex32(uint32_t value) {
    static const char digits[] = "0123456789ABCDEF";
    std::string out = "0x";
    for (int shift = 28; shift >= 0; shift -= 4) {
        out += digits[(value >> shift) & 0xF];
    }
    return out;
}

Result invalid(std::string problem) {
    Result result;
    result.status = Status::Invalid;
    result.problem = std::move(problem);
    return result;
}

} // namespace

uint32_t crc32(std::span<const uint8_t> data) {
    uint32_t crc = 0xFFFFFFFFu;
    for (uint8_t byte : data) {
        crc ^= byte;
        for (int bit = 0; bit < 8; bit++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

size_t blockSize(PayloadKind kind) {
    return HeaderSize + payloadSizeFor(kind) + CrcSize;
}

Result decode(std::span<const uint8_t> region, PayloadKind expected) {
    /*! 1. Magic: without it there is no new-format block */
    if (region.size() < sizeof(Magic)) {
        return Result{};
    }
    for (size_t i = 0; i < sizeof(Magic); i++) {
        if (region[i] != Magic[i]) {
            return Result{};
        }
    }

    /*! 2. Header */
    if (region.size() < HeaderSize) {
        return invalid("the region is too small for the info header");
    }
    const uint16_t layoutVersion = get16(region, OffLayoutVersion);
    if (layoutVersion != LayoutVersion) {
        return invalid("unknown layout version " + std::to_string(layoutVersion));
    }
    const uint8_t payloadKind = region[OffPayloadKind];
    if (payloadKind != static_cast<uint8_t>(PayloadKind::Ftdi) && payloadKind != static_cast<uint8_t>(PayloadKind::OpalKelly)) {
        return invalid("unknown payload kind " + std::to_string(payloadKind));
    }
    if (payloadKind != static_cast<uint8_t>(expected)) {
        return invalid("payload kind " + std::to_string(payloadKind) + " instead of " +
                       std::to_string(static_cast<unsigned>(expected)));
    }
    const uint16_t payloadLength = get16(region, OffPayloadLength);
    if (payloadLength != payloadSizeFor(expected)) {
        return invalid("payload length " + std::to_string(payloadLength) + " instead of " +
                       std::to_string(payloadSizeFor(expected)));
    }

    /*! 3. CRC */
    const size_t crcOffset = HeaderSize + payloadLength;
    if (region.size() < crcOffset + CrcSize) {
        return invalid("the info block does not fit in the region (" + std::to_string(region.size()) + " bytes)");
    }
    const uint32_t stored = get32(region, crcOffset);
    const uint32_t computed = crc32(region.first(crcOffset));
    if (stored != computed) {
        return invalid("CRC mismatch (stored " + hex32(stored) + ", computed " + hex32(computed) + ")");
    }

    /*! 4. Fields */
    Result result;
    Fields &f = result.fields;
    f.layoutVersion = layoutVersion;
    f.productVersion = get16(region, OffProductVersion);
    f.productSubversion = get16(region, OffProductSubversion);
    f.fwMajor = get16(region, OffFwMajor);
    f.fwMinor = get16(region, OffFwMinor);
    f.fwPatch = get16(region, OffFwPatch);
    f.protocol = get16(region, OffProtocol);
    if (expected == PayloadKind::Ftdi) {
        /*! Unknown hardware codes are kept as they are: they do not invalidate the block */
        f.ftdi.maintenanceChannel = region[OffSpecific];
        f.ftdi.fpgaModel = region[OffSpecific + 1];
        f.ftdi.masterFlash = region[OffSpecific + 2];
        f.ftdi.hasCalEeprom = region[OffSpecific + 3];
    }
    else {
        /*! Printable ASCII, then only 0x00 up to 16 bytes */
        const std::span<const uint8_t> serial = region.subspan(OffSpecific, SecondarySerialLength);
        size_t length = 0;
        while (length < serial.size() && serial[length] != 0x00) {
            length++;
        }
        for (size_t i = length; i < serial.size(); i++) {
            if (serial[i] != 0x00) {
                return invalid("invalid padding of the secondary serial");
            }
        }
        for (size_t i = 0; i < length; i++) {
            if (!isPrintable(serial[i])) {
                return invalid("the secondary serial contains non printable characters");
            }
        }
        f.secondarySerial.assign(serial.begin(), serial.begin() + length);
    }
    result.status = Status::Valid;
    return result;
}

const char * toString(Status status) {
    switch (status) {
    case Status::Valid:
        return "Valid";
    case Status::NotPresent:
        return "NotPresent";
    case Status::Invalid:
        return "Invalid";
    }
    return "?";
}

} // namespace InfoLayout
